// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"

using namespace slang;
using namespace slang::ast;
using namespace slang::syntax;

namespace explicit_enum_base_type {

static bool hasExplicitSizedLogicBase(const EnumTypeSyntax& syntax) {
    if (!syntax.baseType)
        return false;

    if (!IntegerTypeSyntax::isKind(syntax.baseType->kind))
        return false;

    auto& integerType = syntax.baseType->as<IntegerTypeSyntax>();
        return integerType.keyword.kind == parsing::TokenKind::LogicKeyword &&
            !integerType.dimensions.empty();
}

struct EnumVisitor : SyntaxVisitor<EnumVisitor> {
    void handle(const EnumTypeSyntax& syntax) {
        if (!hasExplicitSizedLogicBase(syntax))
            foundEnums.push_back(&syntax);
    }

    std::vector<const EnumTypeSyntax*> foundEnums;
};

struct MainVisitor : TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (!symbol.getSyntax())
            return;

        EnumVisitor visitor;
        symbol.getSyntax()->visit(visitor);
        for (const auto* enumSyntax : visitor.foundEnums)
            diags.add(diag::ExplicitEnumBaseType, enumSyntax->keyword.location());
    }
};

} // namespace explicit_enum_base_type

using namespace explicit_enum_base_type;

class ExplicitEnumBaseType final : public TidyCheck {
public:
    explicit ExplicitEnumBaseType(TidyKind kind,
                                  std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::ExplicitEnumBaseType; }

    DiagnosticSeverity diagDefaultSeverity() const override {
        return DiagnosticSeverity::Warning;
    }

    std::string diagString() const override {
        return "enum declarations should specify an explicit sized logic base type";
    }

    std::string name() const override { return "ExplicitEnumBaseType"; }

    std::string description() const override {
        return R"(Require enums to declare an explicit sized logic base type.

Examples:
1. violation: typedef enum {IDLE, BUSY} state_t;
2. violation: enum bit {A, B} mode;
3. violation: typedef enum int unsigned {S0, S1, S2} state_t;
4. pass: typedef enum logic [0:0] {A, B} mode_t;
5. pass: typedef enum logic [1:0] {IDLE, BUSY, DONE} state_t;)";
    }

    std::string shortDescription() const override {
        return "Require enums to declare an explicit sized logic base type";
    }
};

REGISTER(ExplicitEnumBaseType, ExplicitEnumBaseType, TidyKind::Style)