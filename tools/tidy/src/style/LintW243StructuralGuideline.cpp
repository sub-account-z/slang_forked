// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/CallExpression.h"
#include "slang/ast/symbols/SubroutineSymbols.h"
#include "slang/syntax/AllSyntax.h"

#include <unordered_map>
#include <vector>

using namespace slang;
using namespace slang::ast;

namespace lint_w243_structural_guideline {

struct TaskNode {
    std::vector<std::pair<const SubroutineSymbol*, SourceLocation>> callees;
    SourceLocation recursiveLocation;
    int index = -1;
    int lowlink = -1;
    bool onStack = false;
};

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    std::unordered_map<const SubroutineSymbol*, TaskNode> tasks;

    void handle(const slang::ast::SubroutineSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.subroutineKind != SubroutineKind::Task)
            return;

        auto& node = tasks[&symbol];
        symbol.visitStmts(makeVisitor([&](auto&, const CallExpression& expr) {
            if (expr.isSystemCall() || expr.getSubroutineKind() != SubroutineKind::Task)
                return;

            auto* callee = std::get_if<const SubroutineSymbol*>(&expr.subroutine);
            if (!callee)
                return;

            node.callees.emplace_back(*callee, expr.sourceRange.start());
        }));
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

    void finalize() {
        int nextIndex = 0;
        std::vector<const SubroutineSymbol*> stack;

        for (auto& [task, node] : tasks) {
            if (node.index == -1)
                connect(task, nextIndex, stack);
        }

        for (auto& [task, node] : tasks) {
            if (node.recursiveLocation)
                diags.add(diag::LintW243StructuralGuideline, node.recursiveLocation);
        }
    }

    void connect(const SubroutineSymbol* task, int& nextIndex,
                 std::vector<const SubroutineSymbol*>& stack) {
        auto& node = tasks[task];
        node.index = nextIndex;
        node.lowlink = nextIndex;
        nextIndex++;
        stack.push_back(task);
        node.onStack = true;

        for (auto& [callee, location] : node.callees) {
            auto& calleeNode = tasks[callee];
            if (calleeNode.index == -1) {
                connect(callee, nextIndex, stack);
                node.lowlink = std::min(node.lowlink, calleeNode.lowlink);
            }
            else if (calleeNode.onStack) {
                node.lowlink = std::min(node.lowlink, calleeNode.index);
            }

            if (callee == task)
                node.recursiveLocation = location;
        }

        if (node.lowlink != node.index)
            return;

        std::vector<const SubroutineSymbol*> component;
        while (!stack.empty()) {
            auto* current = stack.back();
            stack.pop_back();
            tasks[current].onStack = false;
            component.push_back(current);
            if (current == task)
                break;
        }

        if (component.size() <= 1)
            return;

        for (auto* member : component) {
            auto& memberNode = tasks[member];
            if (memberNode.recursiveLocation)
                continue;

            memberNode.recursiveLocation = member->location;
        }
    }
};

} // namespace lint_w243_structural_guideline

using namespace lint_w243_structural_guideline;

class LintW243StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW243StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        visitor.finalize();
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW243StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Recursive task enable";
    }
    std::string name() const override { return "LintW243StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Recursive task enable";
    }
};

REGISTER(LintW243StructuralGuideline, LintW243StructuralGuideline, TidyKind::Style)
