// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#pragma once

#include "ASTHelperVisitors.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/types/AllTypes.h"

namespace slang::tidy::style {

enum class AssignmentTypeCategory {
    Other,
    Integer,
    Real,
    SingleBitScalar,
    MultiBitScalarVector,
    MultiBitIntegral,
};

inline AssignmentTypeCategory classifyAssignmentType(const ast::Type& type) {
    if (type.isError())
        return AssignmentTypeCategory::Other;

    const ast::Type& canonical = type.getCanonicalType();

    if (canonical.kind == ast::SymbolKind::FloatingType) {
        auto floatKind = canonical.as<ast::FloatingType>().floatKind;
        if (floatKind == ast::FloatingType::Real)
            return AssignmentTypeCategory::Real;
    }

    if (canonical.kind == ast::SymbolKind::PredefinedIntegerType) {
        auto integerKind = canonical.as<ast::PredefinedIntegerType>().integerKind;
        if (integerKind == ast::PredefinedIntegerType::Integer)
            return AssignmentTypeCategory::Integer;
    }

    if (canonical.kind == ast::SymbolKind::ScalarType && canonical.getBitWidth() == 1)
        return AssignmentTypeCategory::SingleBitScalar;

    if (canonical.kind == ast::SymbolKind::PackedArrayType && canonical.getBitWidth() > 1) {
        const ast::Type& elementType =
            canonical.as<ast::PackedArrayType>().elementType.getCanonicalType();
        if (elementType.kind == ast::SymbolKind::ScalarType)
            return AssignmentTypeCategory::MultiBitScalarVector;
    }

    if (canonical.isIntegral() && canonical.getBitWidth() > 1)
        return AssignmentTypeCategory::MultiBitIntegral;

    return AssignmentTypeCategory::Other;
}

inline AssignmentTypeCategory classifyAssignmentExpr(const ast::Expression& expr) {
    if (!expr.type || expr.type->isError())
        return AssignmentTypeCategory::Other;

    return classifyAssignmentType(*expr.unwrapImplicitConversions().type);
}

inline bool isSingleBitScalarExpr(const ast::Expression& expr) {
    return classifyAssignmentExpr(expr) == AssignmentTypeCategory::SingleBitScalar;
}

inline bool isMultiBitIntegralExpr(const ast::Expression& expr) {
    if (!expr.type || expr.type->isError())
        return false;

    const ast::Type& canonical = expr.unwrapImplicitConversions().type->getCanonicalType();
    return canonical.isIntegral() && canonical.getBitWidth() > 1;
}

inline bool matchesAssignmentConversion(const ast::Expression& lhs, const ast::Expression& rhs,
                                        AssignmentTypeCategory lhsCategory,
                                        AssignmentTypeCategory rhsCategory) {
    return classifyAssignmentExpr(lhs) == lhsCategory &&
           classifyAssignmentExpr(rhs) == rhsCategory;
}

inline slang::SourceLocation getAssignmentLocation(const ast::AssignmentExpression& expr,
                                                   slang::SourceLocation fallback) {
    return getExpressionSourceLocation(expr.left()).value_or(fallback);
}

} // namespace slang::tidy::style