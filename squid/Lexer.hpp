#pragma once

#include "Tokens.hpp"
#include <string>
#include <expected>
#include <optional>

namespace squid::internals::lexer
{
	struct LexedToken
	{
		std::string raw;
		tokens::TokenType type;
		size_t line;
		size_t column;
	};

	enum class LexerErrorCode
	{
		UnfinishedString,
		InvalidOperator,
		InvalidNumber,
		InvalidCharacter,
		Unknown,
	};

	struct LexerError
	{
		LexerErrorCode code;
		size_t line;
		size_t column;
		std::string raw;
	};

	class Lexer
	{
	public:
		std::expected<std::vector<LexedToken>, LexerError> lex(std::string_view file_data);
	private:

		enum class State
		{
			Default,
			Identifier,
			Number,
			String,
			Operator,
			Comment,
			
			Error,
			End,
		};


		std::string m_buffer;
		std::string m_data;

		size_t m_ptr;
		size_t m_line;
		size_t m_column;

		State m_state;

		std::vector<LexedToken> m_emitted;

		std::optional<LexerError> m_error;

		void consume(void);
		char peek(void);
		char peekNext(void);
		void clearBuffer(void);
		void switchState(State state);
		void emit(LexedToken token);
		void error(LexerError err);
		bool eof(void);
		bool eol(void);
		void appendBuffer(char c);
		std::string_view peek_sv(void);

		// State handlers
		void m_shDefault(void);
		void m_shIdentifier(void);
		void m_shNumber(void);
		void m_shString(void);
		void m_shOperator(void);
		void m_shComment(void);

		// Helper member functions
		std::optional<tokens::TokenType> m_getBufferKW(void) const;
		std::expected<std::vector<LexedToken>, LexerError> m_dispatchState(void);
	};
}