// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/statements/ConditionalStatements.h"
#include "slang/ast/statements/MiscStatements.h"
#include <unordered_map>
#include <unordered_set>
#include <vector>

using namespace slang;
using namespace slang::ast;

namespace starc022414_structural_guideline {

static const ValueSymbol* getBaseValueSymbol(const Expression& expr) {
    if (ValueExpressionBase::isKind(expr.kind))
        return &expr.as<ValueExpressionBase>().symbol;

    if (ElementSelectExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<ElementSelectExpression>().value());

    if (RangeSelectExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<RangeSelectExpression>().value());

    if (MemberAccessExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<MemberAccessExpression>().value());

    return nullptr;
}

struct LatchInfo {
    std::unordered_set<const ValueSymbol*> assigned;
    std::unordered_set<const ValueSymbol*> reads;
    SourceLocation location;
};

static void collectNamedReads(const Expression& expr, std::unordered_set<const ValueSymbol*>& reads) {
    expr.visit(makeVisitor([&](auto&, const NamedValueExpression& valueExpr) {
        auto* value = valueExpr.getSymbolReference();
        auto* symbolRef = value ? value->as_if<ValueSymbol>() : nullptr;
        if (symbolRef)
            reads.emplace(symbolRef);
    }));
}

static void collectLatchInfo(const Statement& statement, LatchInfo& info) {
    switch (statement.kind) {
        case StatementKind::Block:
            collectLatchInfo(statement.as<BlockStatement>().body, info);
            return;
        case StatementKind::List:
            for (auto* child : statement.as<StatementList>().list)
                collectLatchInfo(*child, info);
            return;
        case StatementKind::ExpressionStatement:
            statement.as<ExpressionStatement>().expr.visit(makeVisitor(
                [&](auto&, const AssignmentExpression& expr) {
                    if (auto* lhs = getBaseValueSymbol(expr.left()))
                        info.assigned.emplace(lhs);
                    collectNamedReads(expr.right(), info.reads);
                }));
            return;
        case StatementKind::Conditional: {
            auto& conditional = statement.as<ConditionalStatement>();
            for (auto& condition : conditional.conditions)
                collectNamedReads(*condition.expr, info.reads);
            collectLatchInfo(conditional.ifTrue, info);
            if (conditional.ifFalse)
                collectLatchInfo(*conditional.ifFalse, info);
            return;
        }
        case StatementKind::Timed:
            collectLatchInfo(statement.as<TimedStatement>().stmt, info);
            return;
        default:
            return;
    }
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    std::vector<LatchInfo> latches;

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.procedureKind != ProceduralBlockKind::AlwaysLatch)
            return;

        LatchInfo info;
        info.location = symbol.location;

        collectLatchInfo(symbol.getBody(), info);

        if (!info.assigned.empty())
            latches.emplace_back(std::move(info));
    }

    void finalize() {
        std::unordered_map<const ValueSymbol*, std::unordered_set<const ValueSymbol*>> dependencies;
        std::unordered_map<const ValueSymbol*, SourceLocation> locations;

        for (auto& latch : latches) {
            for (auto* assigned : latch.assigned) {
                locations.emplace(assigned, assigned->location);
                auto& edges = dependencies[assigned];
                for (auto* read : latch.reads)
                    edges.emplace(read);
            }
        }

        std::unordered_set<const ValueSymbol*> reported;
        std::unordered_set<const ValueSymbol*> visiting;
        std::unordered_set<const ValueSymbol*> visited;

        std::function<bool(const ValueSymbol*, const ValueSymbol*)> dfs =
            [&](const ValueSymbol* start, const ValueSymbol* current) {
                if (!visiting.emplace(current).second)
                    return current == start;

                auto it = dependencies.find(current);
                if (it != dependencies.end()) {
                    for (auto* next : it->second) {
                        if (!dependencies.count(next))
                            continue;
                        if (next == start || (!visited.count(next) && dfs(start, next))) {
                            visiting.erase(current);
                            return true;
                        }
                    }
                }

                visiting.erase(current);
                visited.emplace(current);
                return false;
            };

        for (auto& [symbol, _] : dependencies) {
            visiting.clear();
            if (reported.count(symbol))
                continue;
            if (dfs(symbol, symbol)) {
                diags.add(diag::STARC022414StructuralGuideline, locations[symbol]);
                reported.emplace(symbol);
            }
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc022414_structural_guideline

using namespace starc022414_structural_guideline;

class STARC022414StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC022414StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        visitor.finalize();
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC022414StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not create combinational loops through latch structures";
    }
    std::string name() const override { return "STARC022414StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Detects feedback loops formed through latches";
    }
};

REGISTER(STARC022414StructuralGuideline, STARC022414StructuralGuideline, TidyKind::Style)
