#pragma once

#include <expected>

#include "AST.hpp"
#include "Lexer.hpp"


namespace squid::internals::parser
{
	struct ParserError
	{
		enum class Code
		{

		};

		Code type;
		size_t line;
		size_t column;

		std::string raw;
	};

	template<typename T>
	using ParserReturn = std::expected<T, ParserError>;

	class Parser
	{
	public:
		Parser(const std::vector<lexer::LexedToken>& tokens)
			: m_tokens(tokens), m_ptr(0)
		{}
		[[nodiscard]]
		ParserReturn<ast::AstDocument> parse();

	private:
		const std::vector<lexer::LexedToken>& m_tokens;
		std::vector<std::unique_ptr<ast::AstDeclaration>> m_emitted;

		size_t m_ptr;

		[[nodiscard]]
		const lexer::LexedToken& peek() const;
		[[nodiscard]]
		const lexer::LexedToken& peekAhead() const;
		void advance();		// Always consumes
		[[nodiscard]]
		bool check(tokens::TokenType type) const;
		bool match(tokens::TokenType type);	// Consumes if type matches peek().type
		[[nodiscard]]
		bool eof() const;		// check(TokenType::s_eof)
		[[nodiscard]]
		bool eol() const;		// check(TokenType::s_eol)
		[[nodiscard]]
		ParserError error(std::string_view message) const;
		[[nodiscard]]
		ParserReturn<std::unique_ptr<ast::AstDeclaration>> m_parseDeclaration(void);
	
		[[nodiscard]]
		ParserReturn<std::unique_ptr<ast::AstConstDecl>> m_parseConstDecl(void);
		[[nodiscard]]
		ParserReturn<std::unique_ptr<ast::AstIncludeDecl>> m_parseIncludeDecl(void);
		[[nodiscard]]
		ParserReturn<std::unique_ptr<ast::AstQueryDecl>> m_parseQueryDecl(void);
		
		// Requires leaving on EOL and not consuming EOL
		[[nodiscard]]
		ParserReturn<std::unique_ptr<ast::AstExpression>> m_parseExpression(void);
	
		[[nodiscard]]
		ParserReturn<std::unique_ptr<ast::AstFilerefDecl>> m_parseFilerefDecl(void);
		[[nodiscard]]
		ParserReturn<std::unique_ptr<ast::AstParamDecl>> m_parseParamDecl(void);
		[[nodiscard]]
		ParserReturn<std::unique_ptr<ast::AstConstraintDecl>> m_parseConstraintDecl(void);
	};
}
