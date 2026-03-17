// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/ParameterSymbols.h"
#include "slang/ast/symbols/VariableSymbols.h"
#include "slang/ast/types/AllTypes.h"

using namespace slang;
using namespace slang::ast;

namespace enum_state_decl {

static void reportParameterOrder(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::EnumStateDecl, location);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        bool seenRegVariable = false;
        for (auto& member : symbol.members()) {
            if (auto* variable = member.as_if<VariableSymbol>()) {
                auto& canonical = variable->getType().getCanonicalType();
                if (IntegralType::isKind(canonical.kind) &&
                    canonical.as<IntegralType>().isDeclaredReg()) {
                    seenRegVariable = true;
                }
                continue;
            }

            if (seenRegVariable && member.kind == SymbolKind::Parameter) {
                reportParameterOrder(diags, member.location);
                return;
            }
        }

        visitDefault(symbol);
    }
};

} // namespace enum_state_decl

using namespace enum_state_decl;

class EnumStateDecl : public TidyCheck {
public:
    [[maybe_unused]] explicit EnumStateDecl(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::EnumStateDecl; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "The Finite-state machine’s (FSM) enum states parameter declaration should appear before the reg d...";
    }
    std::string name() const override { return "EnumStateDecl"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "The Finite-state machine’s (FSM) enum states parameter declaration should appear before the reg d...";
    }
};

REGISTER(EnumStateDecl, EnumStateDecl, TidyKind::Synthesis)
