// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxTree.h"
#include "slang/syntax/SyntaxVisitor.h"

#include <unordered_map>

using namespace slang;
using namespace slang::ast;
using namespace slang::syntax;

namespace lint_w546_structural_guideline {
struct DuplicateDesignUnitViolation {
    std::string name;
    SourceLocation duplicateLocation;
    SourceLocation previousLocation;
};

struct DesignUnitSyntaxVisitor : SyntaxVisitor<DesignUnitSyntaxVisitor> {
    std::unordered_map<std::string, SourceLocation> seenNames;
    std::optional<DuplicateDesignUnitViolation> violation;

    void note(std::string name, SourceLocation location) {
        if (violation)
            return;

        auto [it, inserted] = seenNames.emplace(name, location);
        if (!inserted) {
            violation = DuplicateDesignUnitViolation{
                std::move(name),
                location,
                it->second,
            };
        }
    }

    void handle(const ModuleDeclarationSyntax& syntax) {
        note(std::string(syntax.header->name.valueText()), syntax.header->name.location());
        visitDefault(syntax);
    }

    void handle(const CheckerDeclarationSyntax& syntax) {
        note(std::string(syntax.name.valueText()), syntax.name.location());
        visitDefault(syntax);
    }

    void handle(const UdpDeclarationSyntax& syntax) {
        note(std::string(syntax.name.valueText()), syntax.name.location());
        visitDefault(syntax);
    }
};

} // namespace lint_w546_structural_guideline

using namespace lint_w546_structural_guideline;

class LintW546StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW546StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        DesignUnitSyntaxVisitor visitor;
        auto* sourceManager = root.getCompilation().getSourceManager();
        for (auto& syntaxTree : root.getCompilation().getSyntaxTrees()) {
            if (!syntaxTree)
                continue;

            syntaxTree->root().visit(visitor);
            if (visitor.violation) {
                auto originalLoc = sourceManager->getFullyOriginalLoc(
                    visitor.violation->previousLocation);
                diagnostics.add(diag::LintW546StructuralGuideline,
                                visitor.violation->duplicateLocation)
                    << visitor.violation->name << sourceManager->getFileName(originalLoc)
                    << uint64_t(sourceManager->getLineNumber(originalLoc));
                break;
            }
        }

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW546StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Duplicate design unit '{}', previously declared in file '{}' at line no '{}'";
    }
    std::string name() const override { return "LintW546StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override { return "Duplicate design unit"; }
};

REGISTER(LintW546StructuralGuideline, LintW546StructuralGuideline, TidyKind::Style)
