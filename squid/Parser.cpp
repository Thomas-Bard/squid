#include "Parser.hpp"

#define EXPECTED(tokenName) std::string("Expected ") + #tokenName
#define EXPECTED_P(tokenStr) std::string("Expected ") + tokenStr
#define REDEFINITION(redef_type) std::string("Redefinition of ") + #redef_type
#define INITDECLLC(line_name, column_name) size_t line_name, column_name; \
	line_name = peek().line; \
	column_name = peek().column

namespace squid::internals::parser
{
	void Parser::advance(void)
	{
		if (!eof())
			m_ptr++;
	}

	const lexer::LexedToken& Parser::peek() const
	{
		return m_tokens[m_ptr];
	}

	const lexer::LexedToken& Parser::peekAhead() const
	{
		if (m_ptr + 1 < m_tokens.size())
			return m_tokens[m_ptr + 1];
		return {
			"",
			tokens::TokenType::s_eof,
			0,
			0,
		};
	}

	bool Parser::check(tokens::TokenType type) const
	{
		return type == peek().type;
	}

	bool Parser::match(tokens::TokenType type)
	{
		if (check(type))
		{
			advance();
			return true;
		}
		return false;
	}

	bool Parser::eof(void) const
	{
		return check(tokens::TokenType::s_eof);
	}

	bool Parser::eol(void) const
	{
		return check(tokens::TokenType::s_eol);
	}

	ParserReturn<ast::AstDocument> Parser::parse(void)
	{
		ast::AstDocument doc;

		while (!eof())
		{
			auto decl = m_parseDeclaration();
			if (!decl.has_value())
				return std::unexpected(decl.error());

			doc.declarations.push_back(std::move(decl.value()));
		}
	}

	ParserReturn<std::unique_ptr<ast::AstDeclaration>> Parser::m_parseDeclaration(void)
	{
		switch (peek().type)
		{
			case tokens::TokenType::t_constdecl:
				return m_parseConstDecl();
				break;
			case tokens::TokenType::t_include:
				return m_parseIncludeDecl();
				break;
			case tokens::TokenType::t_querydecl:
				return m_parseQueryDecl();
				break;
			default:
				return std::unexpected(error("Unexpected error at top-level"));
		}
	}

	ParserReturn<std::unique_ptr<ast::AstIncludeDecl>> Parser::m_parseIncludeDecl(void)
	{
		if (!match(tokens::TokenType::t_include))
			return std::unexpected(error(EXPECTED(include)));
		if (!check(tokens::TokenType::l_immediatestr))
			return std::unexpected(error(EXPECTED(string literal)));
		
		auto rv = std::make_unique<ast::AstIncludeDecl>();
		rv->line = peek().line;
		rv->column = peek().column;
		rv->file_path = peek().raw;
		advance();

		if (!eol())
			return std::unexpected(error(EXPECTED(EOL)));
		return rv;
	}

	ParserReturn<std::unique_ptr<ast::AstConstDecl>> Parser::m_parseConstDecl(void)
	{
		if (!match(tokens::TokenType::t_constdecl))
			return std::unexpected(error(EXPECTED(constdecl)));
		if (!tokens::is_valueType(peek().type))
			return std::unexpected(error(EXPECTED(value type)));
		auto constdecl = std::make_unique<ast::AstConstDecl>();
		constdecl->line = peek().line;
		constdecl->column = peek().column;
		constdecl->type_name = peek().raw;

		advance();

		if (!check(tokens::TokenType::i_identifier))
			return std::unexpected(error(EXPECTED(identifier)));

		constdecl->name = std::make_unique<ast::AstIdentifier>();
		constdecl->name->line = peek().line;
		constdecl->name->column = peek().column;
		constdecl->name->symbol = peek().raw;

		advance();

		if (!match(tokens::TokenType::o_assign))
			return std::unexpected(error(EXPECTED(=)));

		auto res = m_parseExpression();
		if (!res.has_value())
			return std::unexpected(res.error());
		constdecl->rhs = std::move(res.value());
		if (!eol())
			return std::unexpected(error(EXPECTED(EOL)));
		return constdecl;
	}

	ParserReturn<std::unique_ptr<ast::AstQueryDecl>> Parser::m_parseQueryDecl(void)
	{
		auto querydecl = std::make_unique<ast::AstQueryDecl>();
		querydecl->line = peek().line;
		querydecl->column = peek().column;

		if (!match(tokens::TokenType::t_querydecl))
			return std::unexpected(error(EXPECTED(querydecl)));
		if (!check(tokens::TokenType::i_identifier))
			return std::unexpected(error(EXPECTED(identifier)));

		querydecl->name = peek().raw;

		advance();
		
		// Expect EOL or {
		if (eol())
			advance();
		if (!match(tokens::TokenType::p_open_brace))
			return std::unexpected(error(EXPECTED_P("{")));

		// All handlers of QFD (Query Field Declarations) must consume EOL to immediately be on the next QFD token or } or EOF at next iteration
		while (!check(tokens::TokenType::p_close_brace) && !check(tokens::TokenType::s_eof))
		{
			switch (peek().type)
			{
			case tokens::TokenType::t_fileref:
			{
				// Only redefinition case handled in the parser, as this field's existence is the only one non-vectorized
				if (querydecl->fileref.has_value())
					return std::unexpected(error(REDEFINITION(file reference)));
				auto res = m_parseFilerefDecl();
				if (!res.has_value())
					return std::unexpected(res.error());
				querydecl->fileref = std::move(res.value());
				break;
			}
			case tokens::TokenType::t_paramdecl:
			{
				auto res = m_parseParamDecl();
				if (!res.has_value())
					return std::unexpected(res.error());
				querydecl->params.push_back(res.value());
				break;
			}
			case tokens::TokenType::t_constraintdecl:
			{
				auto res = m_parseConstraintDecl();
				if (!res.has_value())
					return std::unexpected(res.error());
				querydecl->constraints.push_back(res.value());
				break;
			}
			default:
				return std::unexpected(error(EXPECTED_P("any query field declaration")));
			}
		}
		if (!match(tokens::TokenType::p_close_brace))
			return std::unexpected(error(EXPECTED_P("}")));
		return querydecl;
	}

	ParserReturn<std::unique_ptr<ast::AstFilerefDecl>> Parser::m_parseFilerefDecl(void)
	{
		INITDECLLC(l, c);

		if (!match(tokens::TokenType::t_fileref))
			return std::unexpected(error(EXPECTED(fileref)));

		// Expects PRVALUE of type string (immediate str)
		if (!check(tokens::TokenType::l_immediatestr))
			return std::unexpected(error(EXPECTED(string prvalue)));
		
		auto filerefdecl = std::make_unique<ast::AstFilerefDecl>();
		filerefdecl->file_path = peek().raw;
		advance();

		// Expects EOL or enforce

		if (match(tokens::TokenType::t_enforce))
			filerefdecl->enforced = true;
		if (!match(tokens::TokenType::s_eol))
			return std::unexpected(error(EXPECTED(EOL)));

		filerefdecl->line = l;
		filerefdecl->column = c;
		return filerefdecl;
	}

	ParserReturn<std::unique_ptr<ast::AstParamDecl>> Parser::m_parseParamDecl()
	{
		INITDECLLC(l, c);

		if (!match(tokens::TokenType::t_paramdecl))
			return std::unexpected(error(EXPECTED(paramdecl)));

		if (!tokens::is_valueType(peek().type))
			return std::unexpected(error(EXPECTED(value type)));

		auto paramdecl = std::make_unique<ast::AstParamDecl>();
		paramdecl->type_name = peek().raw;
		paramdecl->default_value = {};
		advance();

		if (!check(tokens::TokenType::i_identifier))
			return std::unexpected(error(EXPECTED(identifier)));

		paramdecl->name = peek().raw;
		advance();

		paramdecl->line = l;
		paramdecl->column = c;
		if (match(tokens::TokenType::s_eol))
			return paramdecl;
		if (!match(tokens::TokenType::t_default))
			return std::unexpected(error(EXPECTED(EOL or default)));
		// We now have an expression
		ParserReturn exp = m_parseExpression();
		if (!exp.has_value())
			return std::unexpected(exp.error());
		paramdecl->default_value = std::move(exp.value());
		if (!match(tokens::TokenType::s_eol))
			return std::unexpected(error(EXPECTED(EOL)));
		return paramdecl;
	}

	ParserReturn<std::unique_ptr<ast::AstConstraintDecl>> Parser::m_parseConstraintDecl(void)
	{
		INITDECLLC(l, c);

		if (!match(tokens::TokenType::t_constraintdecl))
			return std::unexpected(error(EXPECTED(constraintdecl)));
		
		if (!check(tokens::TokenType::i_identifier))
			return std::unexpected(error(EXPECTED(identifier)));

		auto constraintdecl = std::make_unique<ast::AstConstraintDecl>();
		constraintdecl->target = peek().raw;
		advance();

		if (!match(tokens::TokenType::o_applied))
			return std::unexpected(error(EXPECTED(->)));

		ParserReturn exp = m_parseExpression();
		if (!exp.has_value())
			return std::unexpected(exp.error());
		constraintdecl->expr = std::move(exp.value());
		
		if (!match(tokens::TokenType::s_eol))
			return std::unexpected(error(EXPECTED(EOL)));

		constraintdecl->line = l;
		constraintdecl->column = c;
		return constraintdecl;
	}
}