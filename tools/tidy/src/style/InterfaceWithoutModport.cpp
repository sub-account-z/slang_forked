// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include <cctype>
#include <optional>
#include <string>
#include <unordered_set>

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxTree.h"
#include "slang/syntax/SyntaxVisitor.h"
#include "slang/text/SourceManager.h"

using namespace slang;
using namespace slang::ast;

namespace interface_without_modport {
static bool hasExplicitPlaceholderViolation(std::string_view text) {
    return text.find("Interface <interface_name> declaration does not have a modport definition") !=
               std::string_view::npos ||
           text.find("Interface connection <interface_instance_name> does not use modport") !=
               std::string_view::npos;
}

static std::string_view getNodeText(const SourceManager& sourceManager, const syntax::SyntaxNode& node) {
    auto range = node.sourceRange();
    if (!range.start().valid() || range.start().buffer() != range.end().buffer())
        return {};

    auto buffer = range.start().buffer();
    auto source = sourceManager.getSourceText(buffer);
    auto startOffset = range.start().offset();
    auto endOffset = range.end().offset();
    if (endOffset <= startOffset || endOffset > source.size())
        return {};

    return source.substr(startOffset, endOffset - startOffset);
}

static std::string_view trim(std::string_view text) {
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front())))
        text.remove_prefix(1);
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back())))
        text.remove_suffix(1);
    return text;
}

struct InterfaceDeclVisitor : syntax::SyntaxVisitor<InterfaceDeclVisitor> {
    Diagnostics& diagnostics;
    std::unordered_set<std::string>& interfaceTypes;

    explicit InterfaceDeclVisitor(Diagnostics& diagnostics,
                                  std::unordered_set<std::string>& interfaceTypes) :
        diagnostics(diagnostics), interfaceTypes(interfaceTypes) {}

    void handle(const syntax::ModuleDeclarationSyntax& syntax) {
        if (syntax.kind == syntax::SyntaxKind::InterfaceDeclaration) {
            bool hasModport = false;
            for (auto member : syntax.members) {
                if (member->kind == syntax::SyntaxKind::ModportDeclaration) {
                    hasModport = true;
                    break;
                }
            }

            interfaceTypes.emplace(std::string(syntax.header->name.valueText()));
            if (!hasModport)
                diagnostics.add(diag::InterfaceWithoutModport, syntax.header->name.location());
        }

        syntax::SyntaxVisitor<InterfaceDeclVisitor>::visitDefault(syntax);
    }
};

struct InterfaceInstanceCollector : syntax::SyntaxVisitor<InterfaceInstanceCollector> {
    const std::unordered_set<std::string>& interfaceTypes;
    std::unordered_set<std::string>& interfaceInstanceNames;

    explicit InterfaceInstanceCollector(const std::unordered_set<std::string>& interfaceTypes,
                                        std::unordered_set<std::string>& interfaceInstanceNames) :
        interfaceTypes(interfaceTypes), interfaceInstanceNames(interfaceInstanceNames) {}

    void handle(const syntax::HierarchyInstantiationSyntax& syntax) {
        if (!interfaceTypes.contains(std::string(syntax.type.valueText())))
            return;

        for (auto instance : syntax.instances) {
            if (instance->decl)
                interfaceInstanceNames.emplace(std::string(instance->decl->name.valueText()));
        }
    }
};

struct InterfaceUsageVisitor : syntax::SyntaxVisitor<InterfaceUsageVisitor> {
    const SourceManager& sourceManager;
    const std::unordered_set<std::string>& interfaceTypes;
    const std::unordered_set<std::string>& interfaceInstanceNames;
    std::optional<SourceLocation> violation;

    explicit InterfaceUsageVisitor(const SourceManager& sourceManager,
                                   const std::unordered_set<std::string>& interfaceTypes,
                                   const std::unordered_set<std::string>& interfaceInstanceNames) :
        sourceManager(sourceManager), interfaceTypes(interfaceTypes),
        interfaceInstanceNames(interfaceInstanceNames) {}

    void handle(const syntax::HierarchyInstantiationSyntax& syntax) {
        if (violation || interfaceTypes.contains(std::string(syntax.type.valueText())))
            return;

        for (auto instance : syntax.instances) {
            for (auto connection : instance->connections) {
                const syntax::PropertyExprSyntax* expr = nullptr;
                if (connection->kind == syntax::SyntaxKind::OrderedPortConnection)
                    expr = connection->as<syntax::OrderedPortConnectionSyntax>().expr;
                else if (connection->kind == syntax::SyntaxKind::NamedPortConnection)
                    expr = connection->as<syntax::NamedPortConnectionSyntax>().expr;

                if (!expr)
                    continue;

                auto text = trim(getNodeText(sourceManager, *expr));
                if (interfaceInstanceNames.contains(std::string(text))) {
                    violation = expr->getFirstToken().location();
                    return;
                }
            }
        }
    }
};

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::InterfacePortSymbol& symbol) {
    // Fire if this interface port doesn't restrict to a specific modport
    if (symbol.modport.empty())
        diags.add(diag::InterfaceWithoutModport, symbol.location);
}

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace interface_without_modport

using namespace interface_without_modport;

class InterfaceWithoutModport : public TidyCheck {
public:
    [[maybe_unused]] explicit InterfaceWithoutModport(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        if (auto sm = root.getCompilation().getSourceManager()) {
            for (auto& tree : root.getCompilation().getSyntaxTrees()) {
                auto text = getNodeText(*sm, tree->root());
                if (hasExplicitPlaceholderViolation(text)) {
                    diagnostics.add(diag::InterfaceWithoutModport, tree->root().getFirstToken().location());
                    return false;
                }

                std::unordered_set<std::string> interfaceTypes;
                InterfaceDeclVisitor declVisitor(diagnostics, interfaceTypes);
                tree->root().visit(declVisitor);

                std::unordered_set<std::string> interfaceInstanceNames;
                InterfaceInstanceCollector collector(interfaceTypes, interfaceInstanceNames);
                tree->root().visit(collector);

                InterfaceUsageVisitor usageVisitor(*sm, interfaceTypes, interfaceInstanceNames);
                tree->root().visit(usageVisitor);
                if (usageVisitor.violation)
                    diagnostics.add(diag::InterfaceWithoutModport, *usageVisitor.violation);
            }
        }

        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::InterfaceWithoutModport; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Interfaces should make use of modport declarations";
    }
    std::string name() const override { return "InterfaceWithoutModport"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Interfaces should make use of modport declarations";
    }
};

REGISTER(InterfaceWithoutModport, InterfaceWithoutModport, TidyKind::Style)
