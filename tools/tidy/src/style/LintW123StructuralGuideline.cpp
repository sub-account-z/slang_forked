// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/symbols/VariableSymbols.h"

#include <unordered_map>
#include <unordered_set>

using namespace slang;
using namespace slang::ast;

namespace lint_w123_structural_guideline {

static bool hasUsableType(const Expression& expr) {
    return expr.type && !expr.type->isError();
}

static bool isTrackedInternalValue(const ValueSymbol& symbol) {
    if (symbol.getFirstPortBackref())
        return false;

    if (auto* net = symbol.as_if<NetSymbol>())
        return !net->isImplicit;

    auto* variable = symbol.as_if<VariableSymbol>();
    return variable && variable->kind == SymbolKind::Variable &&
           !variable->flags.has(VariableFlags::CompilerGenerated);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    std::unordered_set<const ValueSymbol*> assignedValues;
    std::unordered_map<const ValueSymbol*, SourceLocation> readValues;

    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void noteRead(const Expression& expr, SourceLocation location) {
        if (!hasUsableType(expr))
            return;

        auto* symbol = expr.getSymbolReference();
        auto* value = symbol ? symbol->as_if<ValueSymbol>() : nullptr;
        if (!value || !isTrackedInternalValue(*value))
            return;

        readValues.emplace(value, location);
    }

    void noteAssigned(const Expression& expr) {
        if (!hasUsableType(expr))
            return;

        auto* symbol = expr.getSymbolReference();
        auto* value = symbol ? symbol->as_if<ValueSymbol>() : nullptr;
        if (!value || !isTrackedInternalValue(*value))
            return;

        assignedValues.emplace(value);
    }

    void handle(const NamedValueExpression& expr) { noteRead(expr, expr.sourceRange.start()); }
    void handle(const ElementSelectExpression& expr) { noteRead(expr.value(), expr.sourceRange.start()); }
    void handle(const RangeSelectExpression& expr) { noteRead(expr.value(), expr.sourceRange.start()); }
    void handle(const MemberAccessExpression& expr) { noteRead(expr.value(), expr.sourceRange.start()); }

    void handle(const AssignmentExpression& expr) {
        noteAssigned(expr.left());
        expr.right().visit(*this);
    }

    void handle(const ContinuousAssignSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        auto* assignment = symbol.getAssignment().as_if<AssignmentExpression>();
        if (!assignment)
            return;

        noteAssigned(assignment->left());
        assignment->right().visit(*this);
    }

    void handle(const InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

    void finalize() {
        for (const auto& [value, location] : readValues) {
            if (!value)
                continue;

            if (!assignedValues.count(value)) {
                diags.add(diag::LintW123StructuralGuideline, location);
                return;
            }
        }
    }
};

} // namespace lint_w123_structural_guideline

using namespace lint_w123_structural_guideline;

class LintW123StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW123StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        visitor.finalize();
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW123StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "A variable has been read but is not set";
    }
    std::string name() const override { return "LintW123StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "A variable has been read but is not set";
    }
};

REGISTER(LintW123StructuralGuideline, LintW123StructuralGuideline, TidyKind::Style)
