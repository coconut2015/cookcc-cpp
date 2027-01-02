// Lexer states named like the variables of the generated lexer and parser, in a grammar with a
// parser, a list, a named group, variable trailing context and BOL, so that most of the generated
// code is there. A variable that hides a state fails the test: -Wshadow, and C4458 of MSVC.

#include "names_parser.hpp"

#include <iostream>
#include <string>
#include <variant>

class [[cookcc::option (base = NamesParser, output = "names_parser.hpp", start = program)]]
Names : public NamesParser<Names>
{
public:
    enum class [[cookcc::tokens]]
    Token { WORD, NUMBER };

    [[cookcc::lex ("(?<key>[a-z]+)=", token = WORD)]]
    std::string word () { return std::string (yyText ("key")); }

    [[cookcc::lex ("[0-9]+/[0-9a-f]+h", token = NUMBER)]]
    [[cookcc::lex ("[0-9]+", token = NUMBER)]]
    long number () { return std::stol (std::string (yyText ())); }

    // a # at the start of a line skips the next char
    [[cookcc::lex ("^#")]]
    void skip () { yyBegin (text); }

    [[cookcc::lex (R"(.|\n)", state = "N,arg,avail,baseState,bol,buffer,bufferEnd,bufferSize,c")]]
    [[cookcc::lex (R"(.|\n)", state = "captured,ch,column,count,curLen,current,data,hex,i,input")]]
    [[cookcc::lex (R"(.|\n)", state = "leftOver,length,limit,list,lookPos,lookahead,matched")]]
    [[cookcc::lex (R"(.|\n)", state = "matchedLength,message,more,n,name,names,newState,node")]]
    [[cookcc::lex (R"(.|\n)", state = "pending,pos,ranges,readSize,refresh,result,rule,s,saved")]]
    [[cookcc::lex (R"(.|\n)", state = "sb,serial,size,start,state,states,steps,symbol,t,text")]]
    [[cookcc::lex (R"(.|\n)", state = "toState,token,tokens,total,v,value")]]
    void back () { yyBegin (INITIAL); }

    [[cookcc::lex ("[0-9a-f]+h|[ \n]")]]
    void ignore () {}

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (program, "item+", args = 1)]]
    void program (ASTListNode items)
    {
        for (const auto& entry : items)
        {
            std::cout << std::get<std::string> (entry) << "\n";
        }
    }

    [[cookcc::rule (item, "WORD NUMBER", args = (1, 2))]]
    std::string item (std::string k, long d) { return k + "=" + std::to_string (d); }
};
