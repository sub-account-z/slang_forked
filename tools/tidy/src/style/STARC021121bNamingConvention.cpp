// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/InstanceSymbols.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace starc021121b_naming_convention {

static constexpr size_t kMinInstanceNameLength = 4;
static constexpr size_t kMaxInstanceNameLength = 12;

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const InstanceSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (!symbol.isModule())
            return;

        for (auto& member : symbol.body.members()) {
            if (member.kind != SymbolKind::Instance)
                continue;

            auto& instance = member.as<InstanceSymbol>();
            if (instance.name.size() < kMinInstanceNameLength ||
                instance.name.size() > kMaxInstanceNameLength) {
                diags.add(diag::STARC021121bNamingConvention, instance.location);
                return;
            }
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc021121b_naming_convention

using namespace starc021121b_naming_convention;

class STARC021121bNamingConvention : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC021121bNamingConvention(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC021121bNamingConvention; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override { return "Instance names should be between number of characters in length specified by parameters STARC2002..."; }
    std::string name() const override { return "STARC021121bNamingConvention"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override { return "Instance names should be between number of characters in length specified by parameters STARC2002..."; }
};

REGISTER(STARC021121bNamingConvention, STARC021121bNamingConvention, TidyKind::Style)
