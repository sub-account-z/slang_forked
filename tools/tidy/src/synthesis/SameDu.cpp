// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"

#include <unordered_map>

using namespace slang;
using namespace slang::ast;
using namespace slang::syntax;

namespace same_du {

struct DesignUnitSyntaxVisitor : SyntaxVisitor<DesignUnitSyntaxVisitor> {
    std::unordered_map<std::string, SourceLocation> seenNames;
    std::optional<SourceLocation> violation;

    void handle(const ModuleDeclarationSyntax& syntax) {
        if (violation)
            return;

        auto name = std::string(syntax.header->name.valueText());
        auto [_, inserted] = seenNames.emplace(name, syntax.header->name.location());
        if (!inserted) {
            violation = syntax.header->name.location();
            return;
        }

        visitDefault(syntax);
    }
};

} // namespace same_du

using namespace same_du;

class SameDu : public TidyCheck {
public:
    [[maybe_unused]] explicit SameDu(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        DesignUnitSyntaxVisitor visitor;
        for (auto& syntaxTree : root.getCompilation().getSyntaxTrees()) {
            if (!syntaxTree)
                continue;

            syntaxTree->root().visit(visitor);
            if (visitor.violation) {
                diagnostics.add(diag::SameDu, *visitor.violation);
                break;
            }
        }

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::SameDu; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Same design unit in Verilog and VHDL";
    }
    std::string name() const override { return "SameDu"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Same design unit in Verilog and VHDL";
    }
};

REGISTER(SameDu, SameDu, TidyKind::Synthesis)
