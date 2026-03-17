// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include <unordered_map>
#include <unordered_set>

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/symbols/PortSymbols.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w528_assigned_but_never_read {

static const ValueSymbol* getBaseValueSymbol(const Expression& expr) {
    auto& unwrapped = expr.unwrapImplicitConversions();

    if (ValueExpressionBase::isKind(unwrapped.kind))
        return &unwrapped.as<ValueExpressionBase>().symbol;

    if (ElementSelectExpression::isKind(unwrapped.kind))
        return getBaseValueSymbol(unwrapped.as<ElementSelectExpression>().value());

    if (RangeSelectExpression::isKind(unwrapped.kind))
        return getBaseValueSymbol(unwrapped.as<RangeSelectExpression>().value());

    if (MemberAccessExpression::isKind(unwrapped.kind))
        return getBaseValueSymbol(unwrapped.as<MemberAccessExpression>().value());

    return nullptr;
}

static bool isConsumedOutsideScope(const ValueSymbol& symbol) {
    auto* port = symbol.as_if<PortSymbol>();
    if (!port)
        return false;

    return port->direction == ArgumentDirection::Out ||
           port->direction == ArgumentDirection::InOut;
}

struct SymbolUsageCollector : ASTVisitor<SymbolUsageCollector, true, true, false, true> {
    std::unordered_map<const ValueSymbol*, SourceLocation> assignments;
    std::unordered_set<const ValueSymbol*> reads;
    std::unordered_set<const ValueSymbol*> externallyConsumed;
    std::unordered_set<std::string_view> externallyConsumedNames;

    void noteExternallyConsumed(const PortSymbol& symbol) {
        if (symbol.direction != ArgumentDirection::Out &&
            symbol.direction != ArgumentDirection::InOut) {
            return;
        }

        externallyConsumedNames.emplace(symbol.name);

        if (symbol.internalSymbol) {
            if (auto* value = symbol.internalSymbol->as_if<ValueSymbol>())
                externallyConsumed.emplace(value);
        }
    }

    void handle(const PortSymbol& symbol) { noteExternallyConsumed(symbol); }

    void handle(const AssignmentExpression& expr) {
        noteAssignment(expr.left());
        expr.right().visit(*this);
    }

    void handle(const NamedValueExpression& expr) { noteRead(expr.symbol, expr.sourceRange.start()); }

    void handle(const ElementSelectExpression& expr) {
        if (auto* symbol = getBaseValueSymbol(expr))
            noteRead(*symbol, expr.sourceRange.start());

        expr.selector().visit(*this);
    }

    void handle(const RangeSelectExpression& expr) {
        if (auto* symbol = getBaseValueSymbol(expr))
            noteRead(*symbol, expr.sourceRange.start());

        expr.left().visit(*this);
        expr.right().visit(*this);
    }

    void handle(const MemberAccessExpression& expr) {
        if (auto* symbol = getBaseValueSymbol(expr))
            noteRead(*symbol, expr.sourceRange.start());

        visitDefault(expr);
    }

    void noteAssignment(const Expression& lhs) {
        auto* symbol = getBaseValueSymbol(lhs);
        if (!symbol || symbol->kind == SymbolKind::Port || isConsumedOutsideScope(*symbol) ||
            externallyConsumed.contains(symbol) ||
            externallyConsumedNames.contains(symbol->name))
            return;

        auto location = lhs.sourceRange.start();
        auto [it, inserted] = assignments.emplace(symbol, location);
        if (!inserted && location < it->second)
            it->second = location;
    }

    void noteRead(const ValueSymbol& symbol, SourceLocation) {
        reads.emplace(&symbol);
    }
};

struct MainVisitor : ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : diagnostics(diagnostics) {}

    void handle(const InstanceBodySymbol& symbol) {
        if (location || !diagnostics.empty())
            return;

        SymbolUsageCollector usageCollector;
        for (auto& member : symbol.members()) {
            if (auto* port = member.as_if<PortSymbol>())
                usageCollector.noteExternallyConsumed(*port);
        }
        symbol.visit(usageCollector);

        for (auto& [value, assignmentLoc] : usageCollector.assignments) {
            if (usageCollector.externallyConsumed.contains(value) ||
                usageCollector.externallyConsumedNames.contains(value->name))
                continue;

            if (!usageCollector.reads.contains(value)) {
                location = assignmentLoc;
                return;
            }
        }
    }

    Diagnostics& diagnostics;
    std::optional<SourceLocation> location;
};

} // namespace lint_w528_assigned_but_never_read

using namespace lint_w528_assigned_but_never_read;

class LintW528AssignedButNeverRead : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW528AssignedButNeverRead(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);

        if (visitor.location)
            diagnostics.add(diag::LintW528AssignedButNeverRead, *visitor.location);

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW528AssignedButNeverRead; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "A signal or variable is set but never read";
    }
    std::string name() const override { return "LintW528AssignedButNeverRead"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "A signal or variable is set but never read";
    }
};

REGISTER(LintW528AssignedButNeverRead, LintW528AssignedButNeverRead, TidyKind::Synthesis)
