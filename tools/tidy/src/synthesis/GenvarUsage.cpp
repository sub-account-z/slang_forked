// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/MemberSymbols.h"
#include "slang/ast/symbols/ParameterSymbols.h"

#include <unordered_map>
#include <unordered_set>

using namespace slang;
using namespace slang::ast;

namespace genvar_usage {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    std::unordered_map<BufferID, std::unordered_map<std::string_view, SourceLocation>> declaredGenvars;
    std::unordered_map<BufferID, std::unordered_set<std::string_view>> usedGenvars;

    void handle(const GenvarSymbol& symbol) {
        declaredGenvars[symbol.location.buffer()].emplace(symbol.name, symbol.location);
    }

    void handle(const ParameterSymbol& symbol) {
        if (!symbol.isFromGenvar())
            return;

        usedGenvars[symbol.location.buffer()].emplace(symbol.name);
    }

    void handle(const InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace genvar_usage

using namespace genvar_usage;

class GenvarUsage : public TidyCheck {
public:
    [[maybe_unused]] explicit GenvarUsage(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);

        for (const auto& [buffer, declarations] : visitor.declaredGenvars) {
            auto usedIt = visitor.usedGenvars.find(buffer);
            const auto* used = usedIt == visitor.usedGenvars.end() ? nullptr : &usedIt->second;

            for (const auto& [name, location] : declarations) {
                if (!used || !used->contains(name)) {
                    diagnostics.add(diag::GenvarUsage, location);
                    return false;
                }
            }
        }

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::GenvarUsage; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Genvar variable has been defined but not used";
    }
    std::string name() const override { return "GenvarUsage"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Genvar variable has been defined but not used";
    }
};

REGISTER(GenvarUsage, GenvarUsage, TidyKind::Synthesis)
