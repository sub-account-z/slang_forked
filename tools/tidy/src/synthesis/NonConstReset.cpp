// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/TimingControl.h"
#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/statements/ConditionalStatements.h"
#include "slang/ast/statements/MiscStatements.h"
#include "slang/syntax/SyntaxTree.h"

#include <algorithm>
#include <cctype>
#include <optional>
#include <unordered_set>
#include <vector>

#include "slang/text/SourceManager.h"

using namespace slang;
using namespace slang::ast;

namespace non_const_reset {

static std::string_view trim(std::string_view text) {
    size_t begin = 0;
    while (begin < text.size() && std::isspace(static_cast<unsigned char>(text[begin])))
        begin++;

    size_t end = text.size();
    while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1])))
        end--;

    return text.substr(begin, end - begin);
}

static bool isDecimalDigits(std::string_view text) {
    return !text.empty() && std::all_of(text.begin(), text.end(), [](char ch) {
               return std::isdigit(static_cast<unsigned char>(ch));
           });
}

static bool isUnbasedLiteral(std::string_view text) {
    if (text.size() < 2 || text.front() != '\'')
        return false;

    for (size_t i = 1; i < text.size(); i++) {
        char ch = text[i];
        if (ch != '*' && ch != '0' && ch != '1' && ch != 'x' && ch != 'X' && ch != 'z' && ch != 'Z')
            return false;
    }

    return true;
}

static bool isBasedLiteral(std::string_view text) {
    auto quote = text.find('\'');
    if (quote == std::string_view::npos || quote == 0 || quote + 2 >= text.size())
        return false;

    if (!isDecimalDigits(text.substr(0, quote)))
        return false;

    char base = text[quote + 1];
    if (base != 'b' && base != 'B' && base != 'd' && base != 'D' && base != 'h' && base != 'H' &&
        base != 'o' && base != 'O') {
        return false;
    }

    auto digits = text.substr(quote + 2);
    if (digits.empty())
        return false;

    return std::all_of(digits.begin(), digits.end(), [](char ch) {
        return std::isalnum(static_cast<unsigned char>(ch)) || ch == '_';
    });
}

static bool isConstantLiteralText(std::string_view text) {
    text = trim(text);
    return isDecimalDigits(text) || isUnbasedLiteral(text) || isBasedLiteral(text);
}

static bool isIdentifierStart(char ch) {
    return std::isalpha(static_cast<unsigned char>(ch)) || ch == '_';
}

static bool isIdentifierChar(char ch) {
    return std::isalnum(static_cast<unsigned char>(ch)) || ch == '_' || ch == '$';
}

static bool isWordBoundary(std::string_view text, size_t pos, size_t len) {
    bool leftOk = pos == 0 || !isIdentifierChar(text[pos - 1]);
    bool rightOk = pos + len >= text.size() || !isIdentifierChar(text[pos + len]);
    return leftOk && rightOk;
}

static bool containsIdentifier(std::string_view text, std::string_view ident) {
    for (size_t pos = text.find(ident); pos != std::string_view::npos;
         pos = text.find(ident, pos + ident.size())) {
        if (isWordBoundary(text, pos, ident.size()))
            return true;
    }
    return false;
}

static size_t skipWhitespace(std::string_view text, size_t pos) {
    while (pos < text.size() && std::isspace(static_cast<unsigned char>(text[pos])))
        pos++;
    return pos;
}

static std::optional<std::string_view> parseIdentifier(std::string_view text, size_t& pos) {
    pos = skipWhitespace(text, pos);
    if (pos >= text.size() || !isIdentifierStart(text[pos]))
        return std::nullopt;

    size_t start = pos++;
    while (pos < text.size() && isIdentifierChar(text[pos]))
        pos++;
    return text.substr(start, pos - start);
}

static std::optional<size_t> findMatchingParen(std::string_view text, size_t openPos) {
    int depth = 0;
    for (size_t i = openPos; i < text.size(); i++) {
        if (text[i] == '(')
            depth++;
        else if (text[i] == ')') {
            depth--;
            if (depth == 0)
                return i;
        }
    }
    return std::nullopt;
}

static std::optional<size_t> findAssignmentOperator(std::string_view text) {
    auto nonBlocking = text.find("<=");
    if (nonBlocking != std::string_view::npos)
        return nonBlocking + 2;

    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] != '=')
            continue;

        char prev = i > 0 ? text[i - 1] : '\0';
        char next = i + 1 < text.size() ? text[i + 1] : '\0';
        if (prev == '<' || prev == '>' || prev == '!' || prev == '=' || next == '=')
            continue;
        return i + 1;
    }

    return std::nullopt;
}

static std::string_view getSourceText(const SourceManager& sourceManager, SourceRange range) {
    if (!range.start().valid() || range.start().buffer() != range.end().buffer())
        return {};

    auto buffer = sourceManager.getSourceText(range.start().buffer());
    auto startOffset = range.start().offset();
    auto endOffset = range.end().offset();
    if (endOffset <= startOffset || endOffset > buffer.size())
        return {};

    return buffer.substr(startOffset, endOffset - startOffset);
}

static const ValueSymbol* getBaseValueSymbol(const Expression& expr) {
    if (ValueExpressionBase::isKind(expr.kind))
        return &expr.as<ValueExpressionBase>().symbol;

    if (ElementSelectExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<ElementSelectExpression>().value());

    if (RangeSelectExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<RangeSelectExpression>().value());

    if (MemberAccessExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<MemberAccessExpression>().value());

    return nullptr;
}

static bool isConstantResetAssignment(const Expression& expr) {
    if (expr.getConstant() != nullptr)
        return true;

    auto sourceManager = Registry::getSourceManager();
    if (!sourceManager)
        return false;

    auto text = getSourceText(*sourceManager, expr.sourceRange);
    return isConstantLiteralText(text);
}

static std::unordered_set<const ValueSymbol*> collectAsyncSignals(const ProceduralBlockSymbol& symbol) {
    std::unordered_set<const ValueSymbol*> signals;
    if (symbol.getBody().kind != StatementKind::Timed)
        return signals;

    auto& timed = symbol.getBody().as<TimedStatement>();
    bool firstEdgeSeen = false;
    auto addEvent = [&](const SignalEventControl& event) {
        if (event.edge == EdgeKind::None)
            return;

        auto* symbolRef = getBaseValueSymbol(event.expr);
        if (!symbolRef)
            return;

        if (!firstEdgeSeen) {
            firstEdgeSeen = true;
            return;
        }

        signals.emplace(symbolRef);
    };

    if (timed.timing.kind == TimingControlKind::SignalEvent) {
        addEvent(timed.timing.as<SignalEventControl>());
    }
    else if (timed.timing.kind == TimingControlKind::EventList) {
        for (auto* item : timed.timing.as<EventListControl>().events) {
            if (item->kind == TimingControlKind::SignalEvent)
                addEvent(item->as<SignalEventControl>());
        }
    }

    return signals;
}

static bool expressionUsesAsyncSignal(const Expression& expr,
                                      const std::unordered_set<const ValueSymbol*>& asyncSignals) {
    bool usesAsyncSignal = false;
    expr.visit(makeVisitor(
        [&](auto&, const NamedValueExpression& value) {
            if (asyncSignals.contains(&value.symbol))
                usesAsyncSignal = true;
        },
        [&](auto&, const ElementSelectExpression& value) {
            if (auto* symbol = getBaseValueSymbol(value); symbol && asyncSignals.contains(symbol))
                usesAsyncSignal = true;
        },
        [&](auto&, const RangeSelectExpression& value) {
            if (auto* symbol = getBaseValueSymbol(value); symbol && asyncSignals.contains(symbol))
                usesAsyncSignal = true;
        },
        [&](auto&, const MemberAccessExpression& value) {
            if (auto* symbol = getBaseValueSymbol(value); symbol && asyncSignals.contains(symbol))
                usesAsyncSignal = true;
        }));
    return usesAsyncSignal;
}

static bool branchHasNonConstantResetAssignment(const Statement& stmt, SourceLocation& location) {
    if (stmt.kind == StatementKind::Timed)
        return branchHasNonConstantResetAssignment(stmt.as<TimedStatement>().stmt, location);

    if (stmt.kind == StatementKind::Block)
        return branchHasNonConstantResetAssignment(stmt.as<BlockStatement>().body, location);

    if (stmt.kind == StatementKind::List) {
        for (auto* item : stmt.as<StatementList>().list) {
            if (item && branchHasNonConstantResetAssignment(*item, location))
                return true;
        }
        return false;
    }

    auto* exprStmt = stmt.as_if<ExpressionStatement>();
    if (!exprStmt)
        return false;

    auto& expr = exprStmt->expr.unwrapImplicitConversions();
    auto* assign = expr.as_if<AssignmentExpression>();
    if (!assign)
        return false;

    if (isConstantResetAssignment(assign->right()))
        return false;

    location = assign->right().sourceRange.start();
    return true;
}

static bool findNonConstResetViolation(const Statement& stmt,
                                       const std::unordered_set<const ValueSymbol*>& asyncSignals,
                                       SourceLocation& location) {
    if (stmt.kind == StatementKind::Timed)
        return findNonConstResetViolation(stmt.as<TimedStatement>().stmt, asyncSignals, location);

    if (stmt.kind == StatementKind::Block)
        return findNonConstResetViolation(stmt.as<BlockStatement>().body, asyncSignals, location);

    if (stmt.kind == StatementKind::List) {
        for (auto* item : stmt.as<StatementList>().list) {
            if (item && findNonConstResetViolation(*item, asyncSignals, location))
                return true;
        }
        return false;
    }

    auto* conditional = stmt.as_if<ConditionalStatement>();
    if (!conditional)
        return false;

    for (auto& condition : conditional->conditions) {
        if (expressionUsesAsyncSignal(*condition.expr, asyncSignals) &&
            branchHasNonConstantResetAssignment(conditional->ifTrue, location)) {
            return true;
        }
    }

    if (findNonConstResetViolation(conditional->ifTrue, asyncSignals, location))
        return true;

    if (conditional->ifFalse)
        return findNonConstResetViolation(*conditional->ifFalse, asyncSignals, location);

    return false;
}

static std::optional<size_t> findNonConstResetFromText(std::string_view text) {
    std::vector<std::string> asyncSignals;
    bool firstEdgeSeen = false;
    for (size_t pos = 0; pos < text.size();) {
        auto nextPosedge = text.find("posedge", pos);
        auto nextNegedge = text.find("negedge", pos);
        size_t edgePos = std::min(nextPosedge == std::string_view::npos ? text.size() : nextPosedge,
                                  nextNegedge == std::string_view::npos ? text.size() : nextNegedge);
        if (edgePos == text.size())
            break;

        size_t len = edgePos == nextPosedge ? 7 : 7;
        pos = edgePos + len;
        if (!isWordBoundary(text, edgePos, len))
            continue;

        auto ident = parseIdentifier(text, pos);
        if (!ident)
            continue;

        if (!firstEdgeSeen) {
            firstEdgeSeen = true;
            continue;
        }

        asyncSignals.emplace_back(*ident);
    }

    for (size_t pos = 0; pos < text.size();) {
        auto ifPos = text.find("if", pos);
        if (ifPos == std::string_view::npos)
            break;

        pos = ifPos + 2;
        if (!isWordBoundary(text, ifPos, 2))
            continue;

        auto openParen = text.find('(', pos);
        if (openParen == std::string_view::npos)
            break;

        auto closeParen = findMatchingParen(text, openParen);
        if (!closeParen)
            break;

        auto condition = text.substr(openParen + 1, *closeParen - openParen - 1);
        bool usesAsyncSignal = false;
        for (const auto& signal : asyncSignals) {
            if (containsIdentifier(condition, signal)) {
                usesAsyncSignal = true;
                break;
            }
        }

        size_t stmtStart = skipWhitespace(text, *closeParen + 1);
        if (stmtStart >= text.size())
            break;

        if (text.compare(stmtStart, 5, "begin") == 0) {
            pos = stmtStart + 5;
            continue;
        }

        auto semi = text.find(';', stmtStart);
        if (semi == std::string_view::npos)
            break;

        auto stmtText = text.substr(stmtStart, semi - stmtStart);
        if (usesAsyncSignal) {
            if (auto assignPos = findAssignmentOperator(stmtText)) {
                auto rhs = stmtText.substr(*assignPos);
                if (!isConstantLiteralText(rhs))
                    return stmtStart + *assignPos;
            }
        }

        pos = semi + 1;
    }

    return std::nullopt;
}

static std::optional<SourceLocation> findNonConstResetFromSyntaxTree(const syntax::SyntaxNode& root,
                                                                     const SourceManager& sourceManager) {
    auto range = root.sourceRange();
    if (!range.start().valid() || range.start().buffer() != range.end().buffer())
        return std::nullopt;

    auto buffer = sourceManager.getSourceText(range.start().buffer());
    auto startOffset = range.start().offset();
    auto endOffset = range.end().offset();
    if (endOffset <= startOffset || endOffset > buffer.size())
        return std::nullopt;

    auto text = buffer.substr(startOffset, endOffset - startOffset);
    if (auto offset = findNonConstResetFromText(text))
        return SourceLocation(range.start().buffer(), startOffset + *offset);

    return std::nullopt;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        auto asyncSignals = collectAsyncSignals(symbol);
        if (asyncSignals.empty())
            return;

        SourceLocation location;
        if (findNonConstResetViolation(symbol.getBody(), asyncSignals, location))
            diags.add(diag::NonConstReset, location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace non_const_reset

using namespace non_const_reset;

class NonConstReset : public TidyCheck {
public:
    [[maybe_unused]] explicit NonConstReset(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);

        if (!diagnostics.empty())
            return false;

        if (auto* sm = root.getCompilation().getSourceManager()) {
            for (auto& tree : root.getCompilation().getSyntaxTrees()) {
                if (auto location = findNonConstResetFromSyntaxTree(tree->root(), *sm)) {
                    diagnostics.add(diag::NonConstReset, *location);
                    return false;
                }
            }
        }

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::NonConstReset; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Signals must be reset to constant values";
    }
    std::string name() const override { return "NonConstReset"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Signals must be reset to constant values";
    }
};

REGISTER(NonConstReset, NonConstReset, TidyKind::Synthesis)
