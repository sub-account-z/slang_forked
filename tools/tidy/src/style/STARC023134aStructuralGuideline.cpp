// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"

#include "slang/text/SourceManager.h"

#include <optional>
#include <string>

using namespace slang;
using namespace slang::ast;

namespace starc023134a_structural_guideline {

using namespace slang::syntax;

static std::string_view getNodeText(const SourceManager& sourceManager, const SyntaxNode& node) {
    auto range = node.sourceRange();
    if (!range.start().valid() || range.start().buffer() != range.end().buffer())
        return {};

    auto source = sourceManager.getSourceText(range.start().buffer());
    auto start = range.start().offset();
    auto end = range.end().offset();
    if (end <= start || end > source.size())
        return {};

    return source.substr(start, end - start);
}

static bool isSingleLine(std::string_view text) {
    return text.find('\n') == std::string_view::npos;
}

static bool containsDirectionKeyword(std::string_view text) {
    return text.find("input") != std::string_view::npos || text.find("output") != std::string_view::npos ||
           text.find("inout") != std::string_view::npos;
}

static std::optional<SourceLocation> findMultiPortDeclarationLine(const SourceManager& sourceManager,
                                                                  const SyntaxNode& root) {
    struct DeclarationVisitor : SyntaxVisitor<DeclarationVisitor> {
        const SourceManager& sourceManager;
        std::optional<SourceLocation> location;

        explicit DeclarationVisitor(const SourceManager& sourceManager) : sourceManager(sourceManager) {}

        void handle(const ModuleDeclarationSyntax& syntax) {
            if (location)
                return;

            auto text = getNodeText(sourceManager, *syntax.header);
            if (syntax.header->ports && isSingleLine(text) && containsDirectionKeyword(text) &&
                text.find(',') != std::string_view::npos) {
                location = syntax.header->sourceRange().start();
                return;
            }

            visitDefault(syntax);
        }

        void handle(const PortDeclarationSyntax& syntax) {
            if (!location && syntax.declarators.size() > 1 &&
                isSingleLine(getNodeText(sourceManager, syntax))) {
                location = syntax.sourceRange().start();
                return;
            }
        }

        void handle(const DataDeclarationSyntax& syntax) {
            if (!location && syntax.declarators.size() > 1 &&
                isSingleLine(getNodeText(sourceManager, syntax))) {
                location = syntax.sourceRange().start();
                return;
            }
        }

        void visitDefault(const SyntaxNode& node) {
            if (!location)
                SyntaxVisitor<DeclarationVisitor>::visitDefault(node);
        }
    };

    DeclarationVisitor visitor(sourceManager);
    root.visit(visitor);
    return visitor.location;
}
} // namespace starc023134a_structural_guideline

using namespace starc023134a_structural_guideline;

class STARC023134aStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC023134aStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        auto& sourceManager = *Registry::getSourceManager();
        for (auto& tree : root.getCompilation().getSyntaxTrees()) {
            if (auto location = findMultiPortDeclarationLine(sourceManager, tree->root())) {
                diagnostics.add(diag::STARC023134aStructuralGuideline, *location);
                break;
            }
        }
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC023134aStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Declare only one port or signal per source line";
    }
    std::string name() const override { return "STARC023134aStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects single-line declarations that combine multiple ports or signals";
    }
};

REGISTER(STARC023134aStructuralGuideline, STARC023134aStructuralGuideline, TidyKind::Style)
