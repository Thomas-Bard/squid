#include "Lexer.hpp"

static inline bool isWs(char c) noexcept
{
	return (c == ' ' || c == '\t' || c == '\r');
}

static inline bool isIdable(char c) noexcept
{
	return (
		c >= 'a' && c <= 'z' ||
		c >= 'A' && c <= 'Z' ||
		c == '_'
	);
}

static inline bool isPunc(char c) noexcept
{
	return (
		c == '(' || c == ')' ||
		c == '{' || c == '}'
	);
}

static inline bool isOp(char c) noexcept
{
	return 
		(
			c == '+' ||
			c == '-' ||
			c == '!' ||
			c == '*' ||
			c == '/' ||
			c == '>' ||
			c == '<' ||
			c == '='
		);
}

static inline bool isUnsignedNLTC(char c) noexcept
{
	return (c == 'u');
}

static inline bool isValidOp(std::string_view str) noexcept
{
	try
	{
		// Shutting up the compiler warning
		auto _ =  squid::internals::tokens::operator_map.at(std::string(str));
	}
	catch (...)
	{
		return false;
	}
	return true;
}

namespace squid::internals::lexer
{
	void Lexer::consume(void)
	{
		if (m_ptr < m_data.size())
		{
			m_ptr++;
			m_column++;
		}
	}

	char Lexer::peek(void)
	{
		if (!eof())
			return m_data[m_ptr];
		return 0x00;
	}

	std::string_view Lexer::peek_sv(void)
	{
		return std::string_view(m_data.cbegin() + m_ptr, m_data.cbegin() + m_ptr);
	}

	char Lexer::peekNext(void)
	{
		if (m_ptr + 1 < m_data.size())
			return m_data[m_ptr + 1];
		return 0x00;
	}

	void Lexer::clearBuffer(void)
	{
		m_buffer.clear();
	}

	void Lexer::switchState(Lexer::State state)
	{
		m_state = state;
	}

	void Lexer::emit(LexedToken token)
	{
		m_emitted.emplace_back(token);
	}

	void Lexer::error(LexerError err)
	{
		switchState(State::Error);
		m_error = err;
	}

	bool Lexer::eof(void)
	{
		return m_ptr == m_data.size();
	}

	bool Lexer::eol(void)
	{
		return peek() == '\n';
	}

	std::optional<tokens::TokenType> Lexer::m_getBufferKW(void) const
	{
		tokens::TokenType tt;
		try
		{
			tt = tokens::kw_map.at(m_buffer);
		}
		catch (...)
		{
			return {};
		}
		return tt;
	}

	void Lexer::appendBuffer(char c)
	{
		m_buffer += c;
	}


	std::expected<std::vector<LexedToken>, LexerError> Lexer::lex(std::string_view file_data)
	{
		m_data = file_data;
		m_line = 0;
		m_column = 0;
		m_ptr = 0;
		m_error.reset();
		m_emitted.clear();
		m_buffer.clear();

		m_state = State::Default;

		return m_dispatchState();
	}

	std::expected<std::vector<LexedToken>, LexerError> Lexer::m_dispatchState(void)
	{
		while (m_state != State::End && m_state != State::Error)
		{
			switch (m_state)
			{
			case State::Default:
				m_shDefault();
				break;
			case State::Identifier:
				m_shIdentifier();
				break;
			case State::Number:
				m_shNumber();
				break;
			case State::Operator:
				m_shOperator();
				break;
			case State::String:
				m_shString();
				break;
			case State::Comment:
				m_shComment();
				break;
			default:
				// Wtf is going on ?!
				m_buffer.clear();
				m_data.clear();

				return std::unexpected<LexerError>({
					LexerErrorCode::Unknown,
					m_line,
					m_column,
					""
				});
			}
		}

		if (m_state == State::Error)
		{
			m_buffer.clear();
			m_data.clear();

			if (!m_error.has_value())
			{
				m_error = LexerError{
					LexerErrorCode::Unknown,
					m_line,
					m_column,
					""
				};
			}

			return std::unexpected<LexerError>(m_error.value());
		}

		if (m_state == State::End)
			return m_emitted;
	}


	void Lexer::m_shDefault(void)
	{
		if (isWs(peek()))
		{
			consume();
			return;
		}

		if (eol())
		{
			emit({
				"\n",
				tokens::TokenType::s_eol,
				m_line,
				m_column
			});
			m_line++;
			consume();
			m_column = 0;
			return;
		}

		if (isIdable(peek()))
		{
			switchState(State::Identifier);
			return;
		}

		if (std::isdigit(static_cast<unsigned char>(peek())))
		{
			switchState(State::Number);
			return;
		}

		if (peek() == '"')
		{
			switchState(State::String);
			return;
		}

		if (peek() == '/' && peekNext() == '/')
		{
			switchState(State::Comment);
			return;
		}

		if (isPunc(peek()))
		{
			char p[2] = { peek(), 0x00 };
			emit({
				p,
				tokens::punctuation_map.at(std::string(p)),
				m_line,
				m_column
			});
			consume();
			return;
		}

		if (isOp(peek()))
		{
			switchState(State::Operator);
			return;
		}

		if (eof())
		{
			emit({
				"",
				tokens::TokenType::s_eof,
				m_line,
				m_column
			});
			switchState(State::End);
			return;
		}

		// Keep last, invalid character it is !
		error({
			LexerErrorCode::InvalidCharacter,
			m_line,
			m_column,
			std::string(peek_sv())
		});
		return;
	}

	void Lexer::m_shIdentifier(void)
	{

		size_t sl = m_line, sc = m_column;

		while (isIdable(peek()))
		{
			appendBuffer(peek());
			consume();
		}
		LexedToken token;
		token.raw = m_buffer;
		token.line = sl;
		token.column = sc;
		
		auto rs = m_getBufferKW();
		if (rs.has_value())
			token.type = rs.value();
		else
			token.type = tokens::TokenType::i_identifier;
		emit(token);
		clearBuffer();
		switchState(State::Default);
	}
	
	void Lexer::m_shNumber(void)
	{
		size_t sl = m_line, sc = m_column;

		bool isFloat = false;
		bool isUnsigned = false;

		while (std::isdigit(static_cast<unsigned char>(peek())))
		{
			appendBuffer(peek());
			consume();
		}
		if (peek() == '.')
		{
			isFloat = true;
			if (!std::isdigit(static_cast<unsigned char>(peekNext())))
			{
				error({
					LexerErrorCode::InvalidNumber,
					sl,
					sc,
					m_buffer
				});
				clearBuffer();
				return;
			}
			appendBuffer(peek());
			consume();
			while (std::isdigit(static_cast<unsigned char>(peek())))
			{
				appendBuffer(peek());
				consume();
			}
		}
		if (isUnsignedNLTC(peek()))
		{
			isUnsigned = true;
			consume();
		}
		if (isFloat && isUnsigned)
		{
			error({
					LexerErrorCode::InvalidNumber,
					sl,
					sc,
					m_buffer
				});
			clearBuffer();
			return;
		}
		emit({
			m_buffer,
			isFloat ? (tokens::TokenType::l_immediatefloat) : (isUnsigned ? tokens::TokenType::l_immediateuint : tokens::TokenType::l_immediateint),
			sl,
			sc
		});
		clearBuffer();
		switchState(State::Default);
	}

	void Lexer::m_shString(void)
	{
		size_t sl = m_line, sc = m_column;

		// Skip opening quote
		consume();

		while (peek() != '"' && !eof() && !eol())
		{
			appendBuffer(peek());
			consume();
		}
		if (eol() || eof())
		{
			error({
					LexerErrorCode::UnfinishedString,
					sl,
					sc,
					m_buffer
			});
			clearBuffer();
			return;
		}
		consume();
		emit({
			m_buffer,
			tokens::TokenType::l_immediatestr,
			sl,
			sc
		});
		clearBuffer();
		switchState(State::Default);
	}

	void Lexer::m_shOperator(void)
	{
		size_t sl = m_line, sc = m_column;

		appendBuffer(peek());
		consume();

		while (isOp(peek()))
		{
			appendBuffer(peek());
			if (m_buffer.size() > 2)
			{
				error({
					LexerErrorCode::InvalidOperator,
					sl,
					sc,
					m_buffer
				});
				clearBuffer();
				return;
			}
			consume();
		}
		if (!isValidOp(m_buffer))
		{
			error({
					LexerErrorCode::InvalidOperator,
					sl,
					sc,
					m_buffer
				});
			clearBuffer();
			return;
		}
		emit({
			m_buffer,
			tokens::operator_map.at(m_buffer),
			sl,
			sc
		});
		clearBuffer();
		switchState(State::Default);
	}

	void Lexer::m_shComment(void)
	{
		while (!eol() && !eof())
			consume();
		switchState(State::Default);
	}
}