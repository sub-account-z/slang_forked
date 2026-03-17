// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/InstanceSymbols.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace instance_name_length {

static constexpr size_t kMinInstanceNameLength = 4;
static constexpr size_t kMaxInstanceNameLength = 8;

static bool isInvalidInstanceNameLength(std::string_view name) {
    return name.size() < kMinInstanceNameLength || name.size() > kMaxInstanceNameLength;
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
            if (isInvalidInstanceNameLength(instance.name)) {
                diags.add(diag::InstanceNameLength, instance.location);
                return;
            }
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace instance_name_length

using namespace instance_name_length;

class InstanceNameLength : public TidyCheck {
public:
    [[maybe_unused]] explicit InstanceNameLength(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::InstanceNameLength; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Instance name length does not follow the convention";
    }
    std::string name() const override { return "InstanceNameLength"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Instance name length does not follow the convention";
    }
};

REGISTER(InstanceNameLength, InstanceNameLength, TidyKind::Style)
