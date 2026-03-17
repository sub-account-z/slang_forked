// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"

#include <optional>
#include <unordered_map>
#include <string>

using namespace slang;
using namespace slang::ast;

namespace lint_w423_part_select_range_validity {

static std::string_view getSourceText(const SourceManager& sourceManager, SourceRange range) {
    if (!range.start().valid() || range.start().buffer() != range.end().buffer())
        return {};

    auto textBuffer = sourceManager.getSourceText(range.start().buffer());
    auto startOffset = range.start().offset();
    auto endOffset = range.end().offset();
    if (endOffset <= startOffset || endOffset > textBuffer.size())
        return {};

    return textBuffer.substr(startOffset, endOffset - startOffset);
}

static std::optional<std::string> getPackedRangeText(const Symbol& symbol,
                                                     const SourceManager& sourceManager) {
    auto* declaredType = symbol.getDeclaredType();
    if (!declaredType)
        return std::nullopt;

    auto* typeSyntax = declaredType->getTypeSyntax();
    if (!typeSyntax)
        return std::nullopt;

    auto text = getSourceText(sourceManager, typeSyntax->sourceRange());
    auto start = text.find('[');
    while (start != std::string_view::npos) {
        auto end = text.find(']', start + 1);
        if (end == std::string_view::npos)
            return std::nullopt;

        auto rangeText = text.substr(start, end - start + 1);
        if (rangeText.find(':') != std::string_view::npos)
            return std::string(rangeText);

        start = text.find('[', end + 1);
    }

    return std::nullopt;
}

static std::optional<std::string> getPackedRangeText(const syntax::DataTypeSyntax& typeSyntax,
                                                     const SourceManager& sourceManager) {
    auto text = getSourceText(sourceManager, typeSyntax.sourceRange());
    auto start = text.find('[');
    while (start != std::string_view::npos) {
        auto end = text.find(']', start + 1);
        if (end == std::string_view::npos)
            return std::nullopt;

        auto rangeText = text.substr(start, end - start + 1);
        if (rangeText.find(':') != std::string_view::npos)
            return std::string(rangeText);

        start = text.find('[', end + 1);
    }

    return std::nullopt;
}

static const syntax::DataTypeSyntax* getPortDataType(const syntax::PortHeaderSyntax& header) {
    if (auto* variableHeader = header.as_if<syntax::VariablePortHeaderSyntax>())
        return variableHeader->dataType;

    if (auto* netHeader = header.as_if<syntax::NetPortHeaderSyntax>())
        return netHeader->dataType;

    return nullptr;
}

struct ModuleSyntaxVisitor : syntax::SyntaxVisitor<ModuleSyntaxVisitor> {
    struct PortInfo {
        std::optional<std::string> range;
        SourceLocation location;
    };

    const SourceManager& sourceManager;
    std::optional<SourceLocation> violation;

    explicit ModuleSyntaxVisitor(const SourceManager& sourceManager) : sourceManager(sourceManager) {}

    void handle(const syntax::ModuleDeclarationSyntax& syntax) {
        if (violation)
            return;

        std::unordered_map<std::string, PortInfo> ports;

        for (auto* member : syntax.members) {
            if (!member)
                continue;

            if (auto* portDecl = member->as_if<syntax::PortDeclarationSyntax>()) {
                auto* dataType = getPortDataType(*portDecl->header);
                auto range = dataType ? getPackedRangeText(*dataType, sourceManager) : std::nullopt;
                for (auto* declarator : portDecl->declarators) {
                    ports.insert_or_assign(std::string(declarator->name.valueText()),
                                           PortInfo{range, declarator->sourceRange().start()});
                }
                continue;
            }

            auto checkRedeclaration = [&](const auto& decl) {
                auto range = getPackedRangeText(*decl.type, sourceManager);
                for (auto* declarator : decl.declarators) {
                    auto it = ports.find(std::string(declarator->name.valueText()));
                    if (it != ports.end() && it->second.range != range) {
                        violation = it->second.location;
                        return true;
                    }
                }
                return false;
            };

            if (auto* netDecl = member->as_if<syntax::NetDeclarationSyntax>()) {
                if (checkRedeclaration(*netDecl))
                    return;
                continue;
            }

            if (auto* dataDecl = member->as_if<syntax::DataDeclarationSyntax>()) {
                if (checkRedeclaration(*dataDecl))
                    return;
            }
        }
    }
};

} // namespace lint_w423_part_select_range_validity

using namespace lint_w423_part_select_range_validity;

class LintW423PartSelectRangeValidity : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW423PartSelectRangeValidity(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        if (auto* sourceManager = root.getCompilation().getSourceManager()) {
            ModuleSyntaxVisitor syntaxVisitor(*sourceManager);
            for (auto& tree : root.getCompilation().getSyntaxTrees()) {
                if (!tree)
                    continue;

                tree->root().visit(syntaxVisitor);
                if (syntaxVisitor.violation) {
                    diagnostics.add(diag::LintW423PartSelectRangeValidity, *syntaxVisitor.violation);
                    return false;
                }
            }
        }

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW423PartSelectRangeValidity; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "A port with a range is redeclared with a different range";
    }
    std::string name() const override { return "LintW423PartSelectRangeValidity"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "A port with a range is redeclared with a different range";
    }
};

REGISTER(LintW423PartSelectRangeValidity, LintW423PartSelectRangeValidity, TidyKind::Synthesis)
