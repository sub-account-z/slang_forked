// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/statements/ConditionalStatements.h"
#include "slang/ast/statements/LoopStatements.h"
#include "slang/ast/statements/MiscStatements.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace non_block_assign {

static bool hasBlockingAssignmentInSequential(const Statement& statement) {
    switch (statement.kind) {
        case StatementKind::List:
            for (auto* child : statement.as<StatementList>().list) {
                if (hasBlockingAssignmentInSequential(*child))
                    return true;
            }
            return false;
        case StatementKind::Block:
            return hasBlockingAssignmentInSequential(statement.as<BlockStatement>().body);
        case StatementKind::Timed:
            return hasBlockingAssignmentInSequential(statement.as<TimedStatement>().stmt);
        case StatementKind::Conditional: {
            auto& conditional = statement.as<ConditionalStatement>();
            return hasBlockingAssignmentInSequential(conditional.ifTrue) ||
                   (conditional.ifFalse && hasBlockingAssignmentInSequential(*conditional.ifFalse));
        }
        case StatementKind::Case: {
            auto& caseStmt = statement.as<CaseStatement>();
            for (auto& item : caseStmt.items) {
                if (hasBlockingAssignmentInSequential(*item.stmt))
                    return true;
            }
            return caseStmt.defaultCase && hasBlockingAssignmentInSequential(*caseStmt.defaultCase);
        }
        case StatementKind::PatternCase: {
            auto& caseStmt = statement.as<PatternCaseStatement>();
            for (auto& item : caseStmt.items) {
                if (hasBlockingAssignmentInSequential(*item.stmt))
                    return true;
            }
            return caseStmt.defaultCase && hasBlockingAssignmentInSequential(*caseStmt.defaultCase);
        }
        case StatementKind::ForLoop:
            return hasBlockingAssignmentInSequential(statement.as<ForLoopStatement>().body);
        case StatementKind::ExpressionStatement: {
            bool found = false;
            statement.as<ExpressionStatement>().expr.visit(makeVisitor([&](auto&, const AssignmentExpression& expr) {
                if (!expr.isNonBlocking())
                    found = true;
            }));
            return found;
        }
        default:
            return false;
    }
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (symbol.procedureKind != ProceduralBlockKind::Always &&
            symbol.procedureKind != ProceduralBlockKind::AlwaysFF)
            return;
        auto& body = symbol.getBody();
        if (body.kind != StatementKind::Timed)
            return;
        auto& timed = body.as<TimedStatement>();
        // Check if this is an edge-triggered (sequential) always block
        bool hasEdge = false;
        std::vector<const SignalEventControl*> events;
        if (timed.timing.kind == TimingControlKind::SignalEvent)
            events.push_back(&timed.timing.as<SignalEventControl>());
        else if (timed.timing.kind == TimingControlKind::EventList) {
            for (auto* ev : timed.timing.as<EventListControl>().events)
                if (ev->kind == TimingControlKind::SignalEvent)
                    events.push_back(&ev->as<SignalEventControl>());
        }
        for (auto* ev : events)
            if (ev->edge != EdgeKind::None)
                hasEdge = true;
        if (!hasEdge)
            return;
        // Sequential block — check for blocking assignments
        if (hasBlockingAssignmentInSequential(timed.stmt))
            diags.add(diag::NonBlockAssign, symbol.location);
    }
};

} // namespace non_block_assign

using namespace non_block_assign;

class NonBlockAssign : public TidyCheck {
public:
    [[maybe_unused]] explicit NonBlockAssign(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::NonBlockAssign; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not use blocking assignments in sequential blocks";
    }
    std::string name() const override { return "NonBlockAssign"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Do not use blocking assignments in sequential blocks";
    }
};

REGISTER(NonBlockAssign, NonBlockAssign, TidyKind::Style)
