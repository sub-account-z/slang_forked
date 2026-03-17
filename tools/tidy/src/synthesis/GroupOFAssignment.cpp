// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/Expression.h"
#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxTree.h"
#include "slang/syntax/SyntaxVisitor.h"
#include "slang/text/SourceManager.h"

#include <regex>

using namespace slang;
using namespace slang::ast;

namespace group_of_assignment {

using namespace slang::syntax;

static bool isAssignmentSyntaxKind(SyntaxKind kind) {
    return kind == SyntaxKind::AssignmentExpression ||
           kind == SyntaxKind::NonblockingAssignmentExpression;
}

struct GroupedAssignSyntaxVisitor : SyntaxVisitor<GroupedAssignSyntaxVisitor> {
    std::optional<SourceLocation> location;

    void handle(const BinaryExpressionSyntax& syntax) {
        if (!location && isAssignmentSyntaxKind(syntax.kind) &&
            isAssignmentSyntaxKind(syntax.right->kind)) {
            location = syntax.operatorToken.location();
            return;
        }

        visitDefault(syntax);
    }

    void visitDefault(const SyntaxNode& node) {
        if (!location)
            SyntaxVisitor<GroupedAssignSyntaxVisitor>::visitDefault(node);
    }
};

static std::optional<SourceLocation> findGroupedAssignText(const syntax::SyntaxNode& root,
                                                           const SourceManager& sourceManager) {
    auto range = root.sourceRange();
    if (!range.start().valid() || range.start().buffer() != range.end().buffer())
        return std::nullopt;

    auto buffer = sourceManager.getSourceText(range.start().buffer());
    auto startOffset = range.start().offset();
    auto endOffset = range.end().offset();
    if (endOffset <= startOffset || endOffset > buffer.size())
        return std::nullopt;

    auto text = std::string(buffer.substr(startOffset, endOffset - startOffset));
    std::smatch match;
    static const std::regex groupedAssign(
        R"(\b[A-Za-z_][A-Za-z0-9_$\[\]\.]*\s*=\s*[A-Za-z_][A-Za-z0-9_$\[\]\.]*\s*=)");
    if (!std::regex_search(text, match, groupedAssign))
        return std::nullopt;

    return SourceLocation(range.start().buffer(), startOffset + size_t(match.position()));
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

    void handle(const AssignmentExpression& expr) {
        auto& right = expr.right().unwrapImplicitConversions();
        if (right.kind == ExpressionKind::Assignment)
            diags.add(diag::GroupOFAssignment, expr.sourceRange.start());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace group_of_assignment

using namespace group_of_assignment;

class GroupOFAssignment : public TidyCheck {
public:
    [[maybe_unused]] explicit GroupOFAssignment(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);

        if (!diagnostics.empty())
            return false;

        for (auto& tree : root.getCompilation().getSyntaxTrees()) {
            GroupedAssignSyntaxVisitor syntaxVisitor;
            tree->root().visit(syntaxVisitor);
            if (syntaxVisitor.location) {
                diagnostics.add(diag::GroupOFAssignment, *syntaxVisitor.location);
                break;
            }

            if (auto* sourceManager = root.getCompilation().getSourceManager()) {
                if (auto location = findGroupedAssignText(tree->root(), *sourceManager)) {
                    diagnostics.add(diag::GroupOFAssignment, *location);
                    break;
                }
            }
        }

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::GroupOFAssignment; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Verilog treats differently C-like groups of assignments";
    }
    std::string name() const override { return "GroupOFAssignment"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Verilog treats differently C-like groups of assignments";
    }
};

REGISTER(GroupOFAssignment, GroupOFAssignment, TidyKind::Synthesis)
