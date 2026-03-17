// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"

#include <optional>
#include <string>
#include <unordered_map>

using namespace slang;
using namespace slang::ast;

namespace lint_w240_structural_guideline {

using namespace slang::syntax;

static bool isInputPortHeader(const PortHeaderSyntax& header) {
    if (header.kind == SyntaxKind::VariablePortHeader)
        return header.as<VariablePortHeaderSyntax>().direction.valueText() == "input";

    if (header.kind == SyntaxKind::NetPortHeader)
        return header.as<NetPortHeaderSyntax>().direction.valueText() == "input";

    return false;
}

static std::optional<SourceLocation> findUnusedInput(const SyntaxNode& root) {
    struct ModuleUsageVisitor : SyntaxVisitor<ModuleUsageVisitor> {
        std::optional<SourceLocation> location;

        void handle(const ModuleDeclarationSyntax& module) {
            if (location)
                return;

            struct MemberVisitor : SyntaxVisitor<MemberVisitor> {
                std::unordered_map<std::string, SourceLocation> inputLocations;
                std::unordered_map<std::string, SourceLocation> firstUseLocations;

                void handle(const PortDeclarationSyntax& syntax) {
                    if (!isInputPortHeader(*syntax.header))
                        return;

                    for (auto declarator : syntax.declarators) {
                        inputLocations.emplace(std::string(declarator->name.valueText()),
                                               declarator->name.location());
                    }
                }

                void handle(const IdentifierNameSyntax& syntax) {
                    noteUse(syntax.identifier.valueText(), syntax.identifier.location());
                }

                void handle(const IdentifierSelectNameSyntax& syntax) {
                    noteUse(syntax.identifier.valueText(), syntax.identifier.location());
                    visitDefault(syntax);
                }

            private:
                void noteUse(std::string_view name, SourceLocation location) {
                    auto [it, inserted] = firstUseLocations.emplace(std::string(name), location);
                    if (!inserted && location < it->second)
                        it->second = location;
                }
            } visitor;

            for (auto member : module.members)
                member->visit(visitor);

            for (const auto& [name, declLocation] : visitor.inputLocations) {
                auto it = visitor.firstUseLocations.find(name);
                if (it == visitor.firstUseLocations.end()) {
                    location = declLocation;
                    return;
                }

                auto useLocation = it->second;
                if (declLocation.buffer() == useLocation.buffer() && useLocation > declLocation)
                    continue;

                location = declLocation;
                return;
            }
        }

        void visitDefault(const SyntaxNode& node) {
            if (!location)
                SyntaxVisitor<ModuleUsageVisitor>::visitDefault(node);
        }
    };

    ModuleUsageVisitor visitor;
    root.visit(visitor);
    return visitor.location;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

};

} // namespace lint_w240_structural_guideline

using namespace lint_w240_structural_guideline;

class LintW240StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW240StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        for (auto& tree : root.getCompilation().getSyntaxTrees()) {
            if (auto location = findUnusedInput(tree->root())) {
                diagnostics.add(diag::LintW240StructuralGuideline, *location);
                break;
            }
        }
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW240StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "An input has been declared but is not read";
    }
    std::string name() const override { return "LintW240StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "An input has been declared but is not read";
    }
};

REGISTER(LintW240StructuralGuideline, LintW240StructuralGuideline, TidyKind::Style)
