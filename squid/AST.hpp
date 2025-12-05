#pragma once
#include <vector>
#include <memory>
#include <string>
#include <optional>

#include "Tokens.hpp"

namespace squid::internals::ast
{
	struct AstExpression
	{
		enum class Kind
		{
			Literal,
			Identifier,
			Unary,
			Binary,
			Specifier
		};

		AstExpression(Kind kind)
			: kind(kind), line(0), column(0)
		{};

		Kind kind;
		size_t line;
		size_t column;

		virtual ~AstExpression() = default;
	};

	struct AstSpecifier final : public AstExpression
	{
		enum class Specifier
		{
			Value,
			Size
		};

		AstSpecifier()
			: AstExpression(Kind::Specifier)
		{};

		Specifier specifier;
	};

	struct AstLiteral final : public AstExpression
	{
		enum class Type 
		{
			Int,
			Uint,
			Float,
			String,
			Ndef
		};

		AstLiteral()
			: AstExpression(Kind::Literal), raw("")
		{};

		std::optional<Type> type;
		std::string raw;
	};

	struct AstUnary final : public AstExpression
	{
		AstUnary()
			: AstExpression(Kind::Unary)
		{}
		std::optional<tokens::TokenType> op;
		std::unique_ptr<AstExpression> right;
	};

	struct AstBinary final : public AstExpression
	{
		AstBinary()
			: AstExpression(Kind::Binary) 
		{}
		std::optional<tokens::TokenType> op;
		std::unique_ptr<AstExpression> right;
		std::unique_ptr<AstExpression> left;
	};

	struct AstIdentifier final : public AstExpression
	{
		AstIdentifier()
			: AstExpression(Kind::Identifier)
		{}
		std::string symbol;
	};

	struct AstParamDecl final
	{
		std::string type_name;
		std::string name;
		std::optional<std::unique_ptr<AstExpression>> default_value;

		size_t line;
		size_t column;
	};

	struct AstConstraintDecl final
	{
		std::string target;

		std::unique_ptr<AstExpression> expr;

		size_t line;
		size_t column;
	};

	struct AstFilerefDecl final
	{
		std::string file_path;
		bool enforced;

		size_t line;
		size_t column;
	};
	
	struct AstDeclaration
	{
		enum class Kind
		{
			Const,
			Include,
			Query,
		};

		AstDeclaration(Kind kind)
			: kind(kind), line(0), column(0)
		{}

		Kind kind;
		size_t line;
		size_t column;

		virtual ~AstDeclaration() = default;
	};

	struct AstConstDecl final : public AstDeclaration
	{
		AstConstDecl()
			: AstDeclaration(Kind::Const)
		{}
		std::string type_name;
		std::unique_ptr<AstExpression> rhs;
		std::unique_ptr<AstIdentifier> name;
	};

	struct AstIncludeDecl final : public AstDeclaration
	{
		AstIncludeDecl()
			: AstDeclaration(Kind::Include)
		{}
		std::string file_path;
	};

	struct AstQueryDecl final : public AstDeclaration
	{
		AstQueryDecl()
			: AstDeclaration(Kind::Query)
		{}

		std::string name;

		std::optional<std::unique_ptr<AstFilerefDecl>> fileref;
		std::vector<std::unique_ptr<AstParamDecl>> params;
		std::vector<std::unique_ptr<AstConstraintDecl>> constraints;
	};

	struct AstDocument final
	{
		std::vector<std::unique_ptr<AstDeclaration>> declarations;
	};
}
