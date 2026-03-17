// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"

#include <unordered_map>
#include <unordered_set>

using namespace slang;
using namespace slang::ast;
using namespace slang::syntax;

namespace one_module {

struct ModuleSyntaxVisitor : SyntaxVisitor<ModuleSyntaxVisitor> {
    std::unordered_map<BufferID, size_t> moduleCount;
    std::unordered_set<BufferID> reportedBuffers;
    Diagnostics& diags;

    explicit ModuleSyntaxVisitor(Diagnostics& diagnostics) : diags(diagnostics) {}

    void handle(const ModuleDeclarationSyntax& syntax) {
        auto location = syntax.sourceRange().start();
        auto buffer = location.buffer();
        auto& count = moduleCount[buffer];
        count++;
        if (count == 2 && !reportedBuffers.count(buffer)) {
            diags.add(diag::OneModule, location);
            reportedBuffers.emplace(buffer);
        }

        visitDefault(syntax);
    }
};

} // namespace one_module

using namespace one_module;

class OneModule : public TidyCheck {
public:
    [[maybe_unused]] explicit OneModule(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        ModuleSyntaxVisitor visitor(diagnostics);
        for (auto& syntaxTree : root.getCompilation().getSyntaxTrees()) {
            if (syntaxTree)
                syntaxTree->root().visit(visitor);
        }

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::OneModule; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "At most one module per file";
    }
    std::string name() const override { return "OneModule"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "At most one module per file";
    }
};

REGISTER(OneModule, OneModule, TidyKind::Synthesis)
