// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"

#include <string>
#include <unordered_set>

using namespace slang;

namespace starc023362_structural_guideline {

using namespace slang::syntax;

static bool isClockName(std::string_view name) {
    return name.find("clk") != std::string_view::npos ||
           name.find("clock") != std::string_view::npos;
}

static bool isResetName(std::string_view name) {
    return name.find("rst") != std::string_view::npos ||
           name.find("reset") != std::string_view::npos;
}

struct MixInfo {
    bool hasClock = false;
    bool hasReset = false;
    bool hasBitwise = false;
};

struct ExprMixCollector : SyntaxVisitor<ExprMixCollector> {
    MixInfo info;

    void handle(const IdentifierNameSyntax& syntax) {
        auto name = syntax.identifier.valueText();
        if (isClockName(name))
            info.hasClock = true;
        if (isResetName(name))
            info.hasReset = true;
    }

    void handle(const BinaryExpressionSyntax& syntax) {
        auto op = syntax.operatorToken.rawText();
        if (op == "&" || op == "|" || op == "^" || op == "~^" || op == "^~")
            info.hasBitwise = true;

        SyntaxVisitor<ExprMixCollector>::visitDefault(syntax);
    }
};

static bool mixesClockResetData(const ExpressionSyntax& expr) {
    ExprMixCollector collector;
    expr.visit(collector);
    return collector.info.hasClock && collector.info.hasReset && collector.info.hasBitwise;
}

static bool isAssignmentSyntaxKind(SyntaxKind kind) {
    return kind == SyntaxKind::AssignmentExpression ||
           kind == SyntaxKind::NonblockingAssignmentExpression;
}

struct MixedSignalCollector : SyntaxVisitor<MixedSignalCollector> {
    std::unordered_set<std::string> mixedSignals;

    void handle(const DataDeclarationSyntax& syntax) {
        for (auto* declarator : syntax.declarators) {
            if (declarator->initializer && mixesClockResetData(*declarator->initializer->expr))
                mixedSignals.emplace(std::string(declarator->name.valueText()));
        }

        SyntaxVisitor<MixedSignalCollector>::visitDefault(syntax);
    }

    void handle(const NetDeclarationSyntax& syntax) {
        for (auto* declarator : syntax.declarators) {
            if (declarator->initializer && mixesClockResetData(*declarator->initializer->expr))
                mixedSignals.emplace(std::string(declarator->name.valueText()));
        }

        SyntaxVisitor<MixedSignalCollector>::visitDefault(syntax);
    }
};

struct MixedSignalUseVisitor : SyntaxVisitor<MixedSignalUseVisitor> {
    const std::unordered_set<std::string>& mixedSignals;
    std::optional<SourceLocation> location;

    explicit MixedSignalUseVisitor(const std::unordered_set<std::string>& mixedSignals) :
        mixedSignals(mixedSignals) {}

    void handle(const BinaryExpressionSyntax& syntax) {
        if (location || !isAssignmentSyntaxKind(syntax.kind) || syntax.operatorToken.rawText() != "<=") {
            SyntaxVisitor<MixedSignalUseVisitor>::visitDefault(syntax);
            return;
        }

        if (mixesClockResetData(*syntax.right)) {
            location = syntax.right->sourceRange().start();
            return;
        }

        struct IdentifierFinder : SyntaxVisitor<IdentifierFinder> {
            const std::unordered_set<std::string>& mixedSignals;
            std::optional<SourceLocation>& location;

            IdentifierFinder(const std::unordered_set<std::string>& mixedSignals,
                             std::optional<SourceLocation>& location) :
                mixedSignals(mixedSignals), location(location) {}

            void handle(const IdentifierNameSyntax& syntax) {
                if (!location && mixedSignals.contains(std::string(syntax.identifier.valueText())))
                    location = syntax.identifier.location();
            }
        } finder(mixedSignals, location);

        syntax.right->visit(finder);
    }
};

static std::optional<SourceLocation> findMixedClockResetData(const SyntaxNode& root) {
    MixedSignalCollector collector;
    root.visit(collector);

    MixedSignalUseVisitor visitor(collector.mixedSignals);
    root.visit(visitor);
    return visitor.location;
}

} // namespace starc023362_structural_guideline

using namespace starc023362_structural_guideline;

class STARC023362StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC023362StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        for (auto& tree : root.getCompilation().getSyntaxTrees()) {
            if (auto location = findMixedClockResetData(tree->root())) {
                diagnostics.add(diag::STARC023362StructuralGuideline, *location);
                break;
            }
        }
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC023362StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not mix clock and reset signals together in derived data expressions";
    }
    std::string name() const override { return "STARC023362StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects expressions that combine clock and reset signals into data";
    }
};

REGISTER(STARC023362StructuralGuideline, STARC023362StructuralGuideline, TidyKind::Style)
