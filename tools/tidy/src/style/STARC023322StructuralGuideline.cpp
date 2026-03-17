// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"

#include <unordered_set>

using namespace slang;

namespace starc023322_structural_guideline {

static bool isClockOrResetName(std::string_view name) {
    return name.find("clk") != std::string_view::npos || name.find("clock") != std::string_view::npos ||
           name.find("rst") != std::string_view::npos || name.find("reset") != std::string_view::npos;
}

struct BlackBoxCollector : syntax::SyntaxVisitor<BlackBoxCollector> {
    std::unordered_set<std::string> blackBoxes;

    void handle(const syntax::ModuleDeclarationSyntax& syntax) {
        if (syntax.members.empty())
            blackBoxes.emplace(std::string(syntax.header->name.valueText()));

        syntax::SyntaxVisitor<BlackBoxCollector>::visitDefault(syntax);
    }
};

struct BlackBoxInstanceVisitor : syntax::SyntaxVisitor<BlackBoxInstanceVisitor> {
    Diagnostics& diagnostics;
    const std::unordered_set<std::string>& blackBoxes;
    bool foundViolation = false;

    explicit BlackBoxInstanceVisitor(Diagnostics& diagnostics,
                                     const std::unordered_set<std::string>& blackBoxes) :
        diagnostics(diagnostics), blackBoxes(blackBoxes) {}

    void handle(const syntax::HierarchyInstantiationSyntax& syntax) {
        if (foundViolation || !blackBoxes.contains(std::string(syntax.type.valueText())))
            return;

        for (auto* instance : syntax.instances) {
            if (!instance)
                continue;

            for (auto* connection : instance->connections) {
                if (!connection || connection->kind != syntax::SyntaxKind::NamedPortConnection)
                    continue;

                auto& named = connection->as<syntax::NamedPortConnectionSyntax>();
                bool formalClockReset = isClockOrResetName(named.name.valueText());
                bool actualClockReset = false;
                if (named.expr && named.expr->isKind(syntax::SyntaxKind::IdentifierName)) {
                    actualClockReset = isClockOrResetName(
                        named.expr->as<syntax::IdentifierNameSyntax>().identifier.valueText());
                }

                if (!formalClockReset && !actualClockReset)
                    continue;

                auto location = named.name.location();
                if (named.expr)
                    location = named.expr->sourceRange().start();

                diagnostics.add(diag::STARC023322StructuralGuideline, location);
                foundViolation = true;
                return;
            }
        }
    }
};

} // namespace starc023322_structural_guideline

using namespace starc023322_structural_guideline;

class STARC023322StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC023322StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        BlackBoxCollector collector;
        for (auto& tree : root.getCompilation().getSyntaxTrees())
            tree->root().visit(collector);

        BlackBoxInstanceVisitor visitor(diagnostics, collector.blackBoxes);
        for (auto& tree : root.getCompilation().getSyntaxTrees()) {
            tree->root().visit(visitor);
            if (!diagnostics.empty())
                break;
        }

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC023322StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not connect clock or reset signals directly into black-box instances";
    }
    std::string name() const override { return "STARC023322StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects clock or reset hookups on black-box instance ports";
    }
};

REGISTER(STARC023322StructuralGuideline, STARC023322StructuralGuideline, TidyKind::Style)
