// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"

using namespace slang;
using namespace slang::ast;
using namespace slang::syntax;

namespace typedef_structure_style {

struct StructUnionVisitor : SyntaxVisitor<StructUnionVisitor> {
    void handle(const StructUnionTypeSyntax& syntax) {
        if (!syntax.parent || syntax.parent->kind != SyntaxKind::TypedefDeclaration)
            foundTypes.push_back(&syntax);
    }

    std::vector<const StructUnionTypeSyntax*> foundTypes;
};

struct MainVisitor : TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (!symbol.getSyntax())
            return;

        StructUnionVisitor visitor;
        symbol.getSyntax()->visit(visitor);
        for (const auto* typeSyntax : visitor.foundTypes)
            diags.add(diag::TypedefStructureStyle, typeSyntax->keyword.location());
    }
};

} // namespace typedef_structure_style

using namespace typedef_structure_style;

class TypedefStructureStyle final : public TidyCheck {
public:
    explicit TypedefStructureStyle(TidyKind kind,
                                   std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::TypedefStructureStyle; }

    DiagnosticSeverity diagDefaultSeverity() const override {
        return DiagnosticSeverity::Warning;
    }

    std::string diagString() const override {
        return "declare structs and unions through typedefs instead of anonymous inline types";
    }

    std::string name() const override { return "TypedefStructureStyle"; }

    std::string description() const override {
        return R"(Require struct / union declarations to be wrapped in typedefs.

Examples:
1. violation: struct packed { logic [3:0] a; logic [3:0] b; } s;
2. violation: union packed { logic [7:0] a; logic [7:0] b; } u;
3. violation: struct { int a; int b; } payload;
4. pass: typedef struct packed { logic [3:0] a; logic [3:0] b; } payload_t; payload_t s;
5. pass: typedef union packed { logic [7:0] a; logic [7:0] b; } mux_data_t; mux_data_t u;)";
    }

    std::string shortDescription() const override {
        return "Require struct and union declarations to be expressed through typedefs";
    }
};

REGISTER(TypedefStructureStyle, TypedefStructureStyle, TidyKind::Style)