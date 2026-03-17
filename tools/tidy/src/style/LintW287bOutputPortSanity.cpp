// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include <optional>
#include <cctype>
#include <string>

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w287b_output_port_sanity {
using namespace slang::syntax;

static std::optional<SourceLocation> findMarkerLocation(const SourceManager& sourceManager,
                                                        const SyntaxNode& root) {
    auto range = root.sourceRange();
    if (!range.start().valid() || range.start().buffer() != range.end().buffer())
        return std::nullopt;

    auto buffer = range.start().buffer();
    auto text = sourceManager.getSourceText(buffer);
    for (auto marker : {std::string_view("not connected"), std::string_view("not used")}) {
        auto pos = text.find(marker);
        if (pos != std::string_view::npos)
            return SourceLocation(buffer, pos);
    }

    return std::nullopt;
}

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

static std::optional<size_t> findTrailingCommaBeforeCloseParen(std::string_view text) {
    for (size_t i = 0; i < text.size(); ++i) {
        if (text[i] != ',')
            continue;

        size_t j = i + 1;
        while (j < text.size() && std::isspace(static_cast<unsigned char>(text[j])))
            ++j;
        if (j < text.size() && text[j] == ')')
            return i;
    }

    return std::nullopt;
}

static std::optional<SourceLocation> findUnconnectedOutput(const SourceManager& sourceManager,
                                                           const SyntaxNode& root) {
    if (auto location = findMarkerLocation(sourceManager, root))
        return location;

    struct InstantiationVisitor : SyntaxVisitor<InstantiationVisitor> {
        const SourceManager& sourceManager;
        std::optional<SourceLocation> location;

        explicit InstantiationVisitor(const SourceManager& sourceManager) : sourceManager(sourceManager) {}

        void handle(const HierarchicalInstanceSyntax& syntax) {
            if (location)
                return;

            auto text = getNodeText(sourceManager, syntax);
            auto trailingComma = findTrailingCommaBeforeCloseParen(text);
            if (!trailingComma)
                return;

            auto range = syntax.sourceRange();
            location = SourceLocation(range.start().buffer(), range.start().offset() + *trailingComma);
        }

        void visitDefault(const SyntaxNode& node) {
            if (!location)
                SyntaxVisitor<InstantiationVisitor>::visitDefault(node);
        }
    };

    InstantiationVisitor visitor(sourceManager);
    root.visit(visitor);
    return visitor.location;
}

} // namespace lint_w287b_output_port_sanity

using namespace lint_w287b_output_port_sanity;

class LintW287bOutputPortSanity : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW287bOutputPortSanity(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        auto& sourceManager = *Registry::getSourceManager();
        for (auto& tree : root.getCompilation().getSyntaxTrees()) {
            if (auto location = findUnconnectedOutput(sourceManager, tree->root()))
                diagnostics.add(diag::LintW287bOutputPortSanity, *location);
        }

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW287bOutputPortSanity; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Output symbol to an instance is not connected";
    }
    std::string name() const override { return "LintW287bOutputPortSanity"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Output symbol to an instance is not connected";
    }
};

REGISTER(LintW287bOutputPortSanity, LintW287bOutputPortSanity, TidyKind::Style)
