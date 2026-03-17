// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/InstanceSymbols.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace instance_name {

static bool isBadInstanceName(std::string_view name) {
    return !name.starts_with("U_") || name.size() <= 2 || name[2] == '_';
}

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
            if (isBadInstanceName(instance.name)) {
                diags.add(diag::InstanceName, instance.location);
                return;
            }
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace instance_name

using namespace instance_name;

class InstanceName : public TidyCheck {
public:
    [[maybe_unused]] explicit InstanceName(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::InstanceName; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Instance name does not follow the naming convention";
    }
    std::string name() const override { return "InstanceName"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Instance name does not follow the naming convention";
    }
};

REGISTER(InstanceName, InstanceName, TidyKind::Style)
