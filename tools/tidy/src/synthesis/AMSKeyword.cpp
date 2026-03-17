// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include <algorithm>
#include <cctype>

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"

using namespace slang;
using namespace slang::ast;

namespace ams_keyword {

static bool isWrealToken(const parsing::Token& token) {
    auto text = std::string(token.rawText());
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return text == "wreal";
}

static bool isWrealType(const syntax::DataTypeSyntax& syntax) {
    if (auto* namedType = syntax.as_if<syntax::NamedTypeSyntax>())
        return isWrealToken(namedType->name->getFirstToken());

    if (auto* keywordType = syntax.as_if<syntax::KeywordTypeSyntax>())
        return isWrealToken(keywordType->keyword);

    return false;
}

struct NetTypeVisitor : syntax::SyntaxVisitor<NetTypeVisitor> {
    std::vector<SourceLocation> locations;

    void handle(const syntax::NetDeclarationSyntax& syntax) {
        if (isWrealToken(syntax.netType))
            locations.push_back(syntax.netType.location());
        else if (isWrealType(*syntax.type))
            locations.push_back(syntax.type->getFirstToken().location());
    }

    void handle(const syntax::NetPortHeaderSyntax& syntax) {
        if (isWrealToken(syntax.netType))
            locations.push_back(syntax.netType.location());
        else if (isWrealType(*syntax.dataType))
            locations.push_back(syntax.dataType->getFirstToken().location());
    }

    void handle(const syntax::DataDeclarationSyntax& syntax) {
        if (isWrealType(*syntax.type))
            locations.push_back(syntax.type->getFirstToken().location());
    }

    void handle(const syntax::VariablePortHeaderSyntax& syntax) {
        if (isWrealType(*syntax.dataType))
            locations.push_back(syntax.dataType->getFirstToken().location());
    }
};

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (!symbol.getSyntax())
            return;

        NetTypeVisitor visitor;
        symbol.getSyntax()->visit(visitor);
        for (auto location : visitor.locations)
            diags.add(diag::AMSKeyword, location);
    }
};

} // namespace ams_keyword

using namespace ams_keyword;

class AMSKeyword : public TidyCheck {
public:
    [[maybe_unused]] explicit AMSKeyword(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::AMSKeyword; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Verilog-AMS keyword found";
    }
    std::string name() const override { return "AMSKeyword"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Verilog-AMS keyword found";
    }
};

REGISTER(AMSKeyword, AMSKeyword, TidyKind::Synthesis)
