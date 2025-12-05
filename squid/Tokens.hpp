#pragma once

#include <string>
#include <unordered_map>

#define DECLKW(name) {#name, TokenType::t_##name}
#define DECLVT(name) {#name, TokenType::vt_##name}
#define DECLOP(str, name) {#str, TokenType::o_##name}
#define DECLPU(str, name) {#str, TokenType::p_##name}

namespace squid::internals::tokens
{
	enum class TokenType
	{
		t_constdecl,
		t_querydecl,
		t_paramdecl,
		t_constraintdecl,
		t_default,
		t_fileref,
		t_enforce,
		t_include,
		t_value,
		t_size,
		t_begin,
		t_end,
		t_contains,
		t_in,
		t_and,
		t_or,

		o_applied,
		o_equality,
		o_inequality,
		o_gte,
		o_lte,
		o_gt,
		o_lt,
		o_assign,
		o_add,
		o_sub,
		o_mul,
		o_unary_not,
		o_div,

		p_open_brace,
		p_close_brace,
		p_open_parentheses,
		p_close_parentheses,

		l_immediateint,
		l_immediateuint,
		l_immediatefloat,
		l_immediatestr,

		i_identifier,

		vt_int,
		vt_uint,
		vt_float,
		vt_string,

		s_eol,
		s_eof,
	};

	static const std::unordered_map<std::string, TokenType> kw_map
	{
		DECLKW(constdecl),
		DECLKW(querydecl),
		DECLKW(paramdecl),
		DECLKW(constraintdecl),
		DECLKW(default),
		DECLKW(fileref),
		DECLKW(enforce),
		DECLKW(include),
		DECLKW(value),
		DECLKW(size),
		DECLKW(begin),
		DECLKW(end),
		DECLKW(contains),
		DECLKW(in),
		DECLKW(and),
		DECLKW(or),
		
		DECLVT(int),
		DECLVT(uint),
		DECLVT(float),
		DECLVT(string),
	};
	static const std::unordered_map<std::string, TokenType> operator_map
	{
		DECLOP(->, applied),
		DECLOP(== , equality),
		DECLOP(>= , gte),
		DECLOP(<= , lte),
		DECLOP(> , gt),
		DECLOP(< , lt),
		DECLOP(=, assign),
		DECLOP(-, sub),
		DECLOP(*, mul),
		DECLOP(!, unary_not),
		DECLOP(/ , div),
		DECLOP(+, add),
		DECLOP(!= , inequality),
	};
	static const std::unordered_map<std::string, TokenType> punctuation_map
	{
		DECLPU({, open_brace),
		DECLPU(}, close_brace),
		{"(", TokenType::p_open_parentheses},
		{")", TokenType::p_close_parentheses},
	};
	static const std::unordered_map<std::string, TokenType> valuetype_map
	{
		DECLVT(int),
		DECLVT(uint),
		DECLVT(float),
		DECLVT(string),
	};

	static constexpr bool is_valueType(TokenType tp)
	{
		for (const auto& i : valuetype_map)
		{
			if (tp == i.second)
				return true;
		}
		return false;
	}
}