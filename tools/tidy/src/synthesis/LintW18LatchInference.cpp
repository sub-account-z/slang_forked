// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/analysis/AnalysisManager.h"
#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/statements/ConditionalStatements.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w18_latch_inference {

using namespace slang::analysis;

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

using SymbolSet = std::set<const ValueSymbol*>;

struct FlowState {
    SymbolSet guaranteedAssigned;
    SymbolSet assignedSomewhere;
};

static SymbolSet intersectAssigned(const SymbolSet& left, const SymbolSet& right) {
    SymbolSet result;
    std::set_intersection(left.begin(), left.end(), right.begin(), right.end(),
                          std::inserter(result, result.end()));
    return result;
}

static FlowState analyzeStatement(const Statement& statement, const SymbolSet& input) {
    FlowState result{input, {}};

    switch (statement.kind) {
        case StatementKind::List: {
            auto current = input;
            for (auto* child : statement.as<StatementList>().list) {
                if (!child)
                    continue;

                auto childState = analyzeStatement(*child, current);
                result.assignedSomewhere.insert(childState.assignedSomewhere.begin(),
                                                childState.assignedSomewhere.end());
                current = std::move(childState.guaranteedAssigned);
            }
            result.guaranteedAssigned = std::move(current);
            break;
        }
        case StatementKind::Block:
            return analyzeStatement(statement.as<BlockStatement>().body, input);
        case StatementKind::Timed:
            return analyzeStatement(statement.as<TimedStatement>().stmt, input);
        case StatementKind::ExpressionStatement: {
            auto& expr = statement.as<ExpressionStatement>().expr;
            result.guaranteedAssigned = input;
            if (auto* assign = expr.as_if<AssignmentExpression>()) {
                if (auto* symbol = getBaseValueSymbol(assign->left())) {
                    result.guaranteedAssigned.insert(symbol);
                    result.assignedSomewhere.insert(symbol);
                }
            }
            break;
        }
        case StatementKind::Conditional: {
            auto& conditional = statement.as<ConditionalStatement>();
            auto trueState = analyzeStatement(conditional.ifTrue, input);

            FlowState falseState{input, {}};
            if (conditional.ifFalse)
                falseState = analyzeStatement(*conditional.ifFalse, input);

            result.guaranteedAssigned = intersectAssigned(trueState.guaranteedAssigned,
                                                          falseState.guaranteedAssigned);
            result.assignedSomewhere = trueState.assignedSomewhere;
            result.assignedSomewhere.insert(falseState.assignedSomewhere.begin(),
                                            falseState.assignedSomewhere.end());
            break;
        }
        case StatementKind::Case: {
            auto& caseStmt = statement.as<CaseStatement>();
            bool firstBranch = true;
            for (auto& item : caseStmt.items) {
                auto itemState = analyzeStatement(*item.stmt, input);
                result.assignedSomewhere.insert(itemState.assignedSomewhere.begin(),
                                                itemState.assignedSomewhere.end());
                if (firstBranch) {
                    result.guaranteedAssigned = itemState.guaranteedAssigned;
                    firstBranch = false;
                }
                else {
                    result.guaranteedAssigned = intersectAssigned(result.guaranteedAssigned,
                                                                  itemState.guaranteedAssigned);
                }
            }

            if (caseStmt.defaultCase) {
                auto defaultState = analyzeStatement(*caseStmt.defaultCase, input);
                result.assignedSomewhere.insert(defaultState.assignedSomewhere.begin(),
                                                defaultState.assignedSomewhere.end());
                if (firstBranch)
                    result.guaranteedAssigned = defaultState.guaranteedAssigned;
                else
                    result.guaranteedAssigned = intersectAssigned(result.guaranteedAssigned,
                                                                  defaultState.guaranteedAssigned);
            }
            else if (!firstBranch) {
                result.guaranteedAssigned = intersectAssigned(result.guaranteedAssigned, input);
            }
            break;
        }
        default:
            break;
    }

    return result;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    const AnalysisManager& analysisManager;

    MainVisitor(Diagnostics& diagnostics, const AnalysisManager& analysisManager) :
        TidyVisitor(diagnostics), analysisManager(analysisManager) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.procedureKind != ProceduralBlockKind::AlwaysComb)
            return;

        auto flow = analyzeStatement(symbol.getBody(), {});
        for (auto* assigned : flow.assignedSomewhere) {
            if (!flow.guaranteedAssigned.contains(assigned))
                diags.add(diag::LintW18LatchInference, assigned->location);
        }
    }

    void handle(const VariableSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        auto drivers = analysisManager.getDrivers(symbol);
        for (auto& [driver, _] : drivers) {
            if (driver && driver->source == DriverSource::AlwaysLatch) {
                diags.add(diag::LintW18LatchInference, symbol.location);
                return;
            }
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace lint_w18_latch_inference

using namespace lint_w18_latch_inference;

class LintW18LatchInference : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW18LatchInference(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager& analysisManager) override {
        MainVisitor visitor(diagnostics, analysisManager);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW18LatchInference; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not infer latches";
    }
    std::string name() const override { return "LintW18LatchInference"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Do not infer latches";
    }
};

REGISTER(LintW18LatchInference, LintW18LatchInference, TidyKind::Synthesis)
