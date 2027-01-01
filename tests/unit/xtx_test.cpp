/*
 * Copyright (c) 2026, Heng Yuan
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include "cookcc/xml.hpp"
#include "cookcc/xtx.hpp"
#include "tags/tag.hpp"
#include "xcc/writer.hpp"

#include <doctest.h>

#include <string>
#include <vector>

using namespace cookcc;

namespace
{
    std::string
    xmlError (const std::string& text)
    {
        xml::Element root;
        return xml::parse (text, root);
    }

    std::string
    xtxError (const std::string& body, const std::string& version = "1")
    {
        xtx::Document doc;
        return xtx::read ("<xtx version=\"" + version + "\">" + body + "</xtx>", doc);
    }

    model::StringValue
    stringValue (const std::vector<std::string>& spellings, unsigned line = 3, unsigned column = 10)
    {
        model::StringValue v;
        for (const std::string& s : spellings)
        {
            std::string text;
            REQUIRE (tags::decodeStringLiteral (s, text) == "");
            model::StringPiece piece;
            piece.spelling = s;
            piece.pos.file = "g.hpp";
            piece.pos.line = line;
            piece.pos.column = column;
            v.text += text;
            v.pieces.push_back (piece);
            column += (unsigned)s.size () + 1;
        }
        v.pos = v.pieces[0].pos;
        return v;
    }

    std::string
    at (const model::StringValue& v, std::size_t offset)
    {
        return tags::positionInString (v, offset).str ();
    }
}

TEST_CASE ("xml::parse")
{
    xml::Element root;
    std::string text = "<?xml version=\"1.0\"?>\n<!-- c -->\n<!DOCTYPE a PUBLIC \"x\" \"y\">\n"
                       "<a x=\"1 &lt; 2\" y='&#65;&#x42;&quot;'>\n"
                       "  t&amp;<b/><![CDATA[<raw>&amp;]]><!-- n --><c k=\"v\">in</c>\r\nend</a>\n";
    REQUIRE (xml::parse (text, root) == "");
    CHECK (root.name == "a");
    CHECK (root.line == 4);
    CHECK (*root.attribute ("x") == "1 < 2");
    CHECK (*root.attribute ("y") == "AB\"");
    CHECK (root.attribute ("z") == nullptr);
    REQUIRE (root.children.size () == 2);
    CHECK (root.children[0].name == "b");
    CHECK (root.children[1].text == "in");
    CHECK (root.children[1].line == 5);
    CHECK (root.text == "\n  t&<raw>&amp;\nend");

    // a character reference outside ASCII is UTF-8
    REQUIRE (xml::parse ("<a>&#xe9;&#x1F600;</a>", root) == "");
    CHECK (root.text == "\xc3\xa9\xf0\x9f\x98\x80");

    // line ends: CR LF and CR are one new line in text and CDATA, one space in an attribute
    REQUIRE (xml::parse ("<a x=\"1\r\n2\r3\">a\r\nb<![CDATA[c\r\nd\re]]></a>", root) == "");
    CHECK (*root.attribute ("x") == "1 2 3");
    CHECK (root.text == "a\nbc\nd\ne");

    CHECK (xmlError ("") == "line 1: expected the root element");
    CHECK (xmlError ("<a>") == "line 1: unterminated element <a>");
    CHECK (xmlError ("<a></b>") == "line 1: </b> closes <a>");
    CHECK (xmlError ("<a/><b/>") == "line 1: content after the root element");
    CHECK (xmlError ("<a x=1/>") == "line 1: expected a quoted value for attribute x");
    CHECK (xmlError ("<a x='1' x='2'/>") == "line 1: attribute x given twice");
    CHECK (xmlError ("<a x='<'/>") == "line 1: '<' in the value of attribute x");
    CHECK (xmlError ("<a>&nbsp;</a>") == "line 1: unknown entity '&nbsp;'");
    CHECK (xmlError ("<a>&#0;</a>") == "line 1: bad character reference '&#0;'");
    CHECK (xmlError ("<a>&#xg;</a>") == "line 1: bad character reference '&#xg;'");
    CHECK (xmlError ("<a>&</a>") == "line 1: '&' that does not start a reference");
    CHECK (xmlError ("<a>\n<![CDATA[x</a>") == "line 2: unterminated CDATA section");
    CHECK (xmlError ("<a><!-- x</a>") == "line 1: unterminated comment");
    CHECK (xmlError ("<!DOCTYPE a [<!ENTITY x 'y'>]><a/>") ==
           "line 1: a DOCTYPE with an internal subset is not supported");
}

TEST_CASE ("xtx::read: a document")
{
    std::string text = R"(<?xml version="1.0" encoding="UTF-8"?>
<xtx version="1" generator="1.0.0">
	<messages>
		<warning section="lexer" type="unreachable" id="l3" line="10">never &lt;x&gt;</warning>
		<error section="lexer" type="pattern" id="l1" offset="4" line="9" column="2">bad</error>
	</messages>
	<token name="NUMBER" value="256" readable="number" id="t0"/>
	<lexer table="ecs" unicode="false" eob="true" backup="false" bol="false" bolstates="false" linemode="false" yywrap="false" position="true">
		<stats states="4" classes="3" cases="3" maxsymbol="256" eof="256"/>
		<state name="INITIAL" begin="0"/>
		<case value="1" id="l0" newline="false"><trail from="end" length="2" wholechars="false"/></case>
		<case value="2" id="l1" newline="false">
			<trailsplit><head>1 0</head><tail>0 1 97 97 0</tail></trailsplit>
			<group name="g"><start offset="0" from="start" wholechars="true"><scan chars="97 98" skip="1" wholechars="false"/></start><end offset="1" from="end" wholechars="false"/></group>
		</case>
		<case value="3" internal="eof" newline="true"/>
		<array name="accept" size="4" min="0" max="3">
			0 2 1
			3
		</array>
		<array name="next" size="6" min="-1" max="3" rows="2" columns="3">1 2 3 0 0 -1</array>
	</lexer>
	<parser table="compressed" recovery="true" parseerror="false" ignore="true" capture="false" baseadd="3">
		<stats states="2" rules="2" nonterminals="1"/>
		<symbol value="258" name="expr"/>
		<rule value="2" id="r0" lhs="expr" symbol="258" length="3" symbols="258 43 258"/>
		<rule value="3" internal="*" lhs="@1" symbol="259" length="0" symbols="" terms=""/>
		<array name="rules" size="2" min="0" max="3">0 3</array>
		<array name="base" size="4" min="0" max="2">0 1 0 2</array>
		<array name="gotodefault" size="1" min="0" max="1">1</array>
	</parser>
</xtx>
)";
    xtx::Document doc;
    REQUIRE (xtx::read (text, doc) == "");
    CHECK (doc.version == 1);
    CHECK (doc.generator == "1.0.0");
    REQUIRE (doc.messages.size () == 2);
    CHECK (!doc.messages[0].error);
    CHECK (doc.messages[0].text == "never <x>");
    CHECK (doc.messages[0].offset == -1);
    CHECK (doc.messages[0].line == 10);
    CHECK (doc.messages[1].error);
    CHECK (doc.messages[1].type == "pattern");
    CHECK (doc.messages[1].id == "l1");
    CHECK (doc.messages[1].offset == 4);
    CHECK (doc.messages[1].column == 2);
    REQUIRE (doc.tokens.size () == 1);
    CHECK (doc.tokens[0].readable == "number");

    REQUIRE (doc.lexer);
    const xtx::Lexer& l = *doc.lexer;
    CHECK (l.table == "ecs");
    CHECK (l.eob);
    CHECK (l.position);
    CHECK (l.stats.at ("eof") == 256);
    REQUIRE (l.cases.size () == 3);
    REQUIRE (l.cases[0].trail);
    CHECK (l.cases[0].trail->fromEnd);
    CHECK (l.cases[0].trail->length == 2);
    REQUIRE (l.cases[1].trailSplit);
    CHECK (l.cases[1].trailSplit->tail == std::vector<long>{0, 1, 97, 97, 0});
    REQUIRE (l.cases[1].groups.size () == 1);
    CHECK (l.cases[1].groups[0].start.wholeChars);
    CHECK (l.cases[1].groups[0].start.scans[0].chars == std::vector<long>{97, 98});
    CHECK (l.cases[1].groups[0].end.fromEnd);
    CHECK (l.cases[2].internal == "eof");
    CHECK (l.cases[2].newline);
    REQUIRE (l.array ("accept"));
    CHECK (l.array ("accept")->values == std::vector<long>{0, 2, 1, 3});
    CHECK (l.array ("next")->rows == 2);
    CHECK (l.array ("nul") == nullptr);

    REQUIRE (doc.parser);
    const xtx::Parser& p = *doc.parser;
    CHECK (!p.parseError);
    CHECK (p.ignore);
    CHECK (p.baseAdd == 3);
    REQUIRE (p.rules.size () == 2);
    CHECK (p.rules[0].symbols == std::vector<long>{258, 43, 258});
    CHECK (p.rules[1].internal == "*");
    CHECK (p.rules[1].symbols.empty ());
    CHECK (p.array ("rules")->values.size () == 2);
}

TEST_CASE ("xtx::read: utf8 is there only for UTF-8 lexers")
{
    const std::string start = "<xtx version=\"1\"><lexer table=\"ecs\" unicode=\"false\" ";
    const std::string end = "eob=\"false\" backup=\"false\" bol=\"false\" bolstates=\"false\" "
                            "linemode=\"false\" yywrap=\"false\" position=\"false\"/></xtx>";
    xtx::Document doc;
    REQUIRE (xtx::read (start + end, doc) == "");
    CHECK (!doc.lexer->utf8);
    REQUIRE (xtx::read (start + "utf8=\"true\" " + end, doc) == "");
    CHECK (doc.lexer->utf8);
    REQUIRE (xtx::read (start + "utf8=\"false\" " + end, doc) == "");
    CHECK (!doc.lexer->utf8);
    CHECK (xtx::read (start + "utf8=\"yes\" " + end, doc) ==
           "line 1: <lexer>: attribute utf8 is not true or false: 'yes'");
}

TEST_CASE ("xtx::read: errors")
{
    CHECK (xtxError ("", "2") ==
           "XTX version 2 is newer than this cookcc-cpp reads (1); use a newer cookcc-cpp");
    CHECK (xtxError ("", "x") == "line 1: <xtx>: attribute version is not a number: 'x'");
    xtx::Document doc;
    CHECK (xtx::read ("<cookcc/>", doc) == "line 1: <cookcc>: the document is not XTX");
    CHECK (xtx::read ("<xtx/>", doc) == "line 1: <xtx>: missing attribute version");
    CHECK (xtx::read ("<xtx", doc) == "line 1: unterminated start tag <xtx>");

    const std::string lexer = "<lexer table=\"ecs\" unicode=\"false\" eob=\"false\" "
                              "backup=\"false\" bol=\"false\" bolstates=\"false\" "
                              "linemode=\"false\" yywrap=\"false\" position=\"false\">";
    CHECK (
        xtxError (lexer + "<array name=\"a\" size=\"3\" min=\"0\" max=\"9\">1 2</array></lexer>") ==
        "line 1: <array>: array a has 2 values, not 3");
    CHECK (xtxError (lexer +
                     "<array name=\"a\" size=\"2\" min=\"0\" max=\"9\">1 10</array></lexer>") ==
           "line 1: <array>: array a has 10, outside 0 to 9");
    CHECK (xtxError (lexer +
                     "<array name=\"a\" size=\"2\" min=\"0\" max=\"9\">1 -1</array></lexer>") ==
           "line 1: <array>: array a has -1, outside 0 to 9");
    CHECK (xtxError (lexer +
                     "<array name=\"a\" size=\"2\" min=\"0\" max=\"9\" rows=\"2\" columns=\"2\">1 "
                     "2</array></lexer>") ==
           "line 1: <array>: array a has 2 values, not 2 rows of 2");
    CHECK (
        xtxError (lexer + "<array name=\"a\" size=\"1\" min=\"0\" max=\"9\">1x</array></lexer>") ==
        "line 1: <array>: not a number: '1x'");
    CHECK (xtxError (lexer + "<case value=\"1\" newline=\"maybe\"/></lexer>") ==
           "line 1: <case>: attribute newline is not true or false: 'maybe'");
    CHECK (xtxError (lexer + "<case value=\"1\" newline=\"true\"><x/></case></lexer>") ==
           "line 1: <x>: unexpected in <case>");
    CHECK (xtxError (lexer +
                     "<case value=\"1\" newline=\"true\"><trail from=\"middle\" length=\"1\" "
                     "wholechars=\"false\"/></case></lexer>") ==
           "line 1: <trail>: attribute from is not start or end: 'middle'");
    CHECK (xtxError (lexer +
                     "<case value=\"1\" newline=\"true\"><group name=\"g\"><start offset=\"0\" "
                     "from=\"start\" wholechars=\"false\"/></group></case></lexer>") ==
           "line 1: <group>: missing <end>");
    CHECK (xtxError ("<lexer/>") == "line 1: <lexer>: missing attribute table");
    CHECK (xtxError ("<parser table=\"ecs\" recovery=\"true\" parseerror=\"true\" ignore=\"false\" "
                     "capture=\"false\"><rule value=\"1\" lhs=\"a\" symbol=\"257\" length=\"2\" "
                     "symbols=\"1\"/></parser>") ==
           "line 1: <rule>: length is 2 but symbols has 1");
    CHECK (xtxError ("<messages><note/></messages>") == "line 1: <note>: unexpected in <messages>");
    CHECK (xtxError ("<table/>") == "line 1: <table>: unexpected in <xtx>");
}

TEST_CASE ("xtx::read: compressed parser tables from before CookCC 1.0.0")
{
    // a parser with 3 states and 2 nonterminals
    auto read = [] (const std::string& table, const std::string& arrays)
    {
        return xtxError (
            "<parser table=\"" + table +
            "\" recovery=\"true\" parseerror=\"true\" ignore=\"false\" "
            "capture=\"false\" baseadd=\"4\"><stats states=\"3\" nonterminals=\"2\"/>" +
            arrays + "</parser>");
    };
    const std::string base6 =
        "<array name=\"base\" size=\"6\" min=\"0\" max=\"0\">0 0 0 0 0 0</array>";
    const std::string base7 =
        "<array name=\"base\" size=\"7\" min=\"0\" max=\"0\">0 0 0 0 0 0 0</array>";
    const std::string goto2 =
        "<array name=\"gotodefault\" size=\"2\" min=\"0\" max=\"0\">0 0</array>";
    const std::string goto3 =
        "<array name=\"gotodefault\" size=\"3\" min=\"0\" max=\"0\">0 0 0</array>";
    const std::string old = "the compressed parser tables are not in the format of CookCC 1.0.0; "
                            "use CookCC 1.0.0 or newer, or a new build of its master branch";

    CHECK (read ("compressed", base6 + goto2) == "");
    // the old tables: a goto default for each state, or none
    CHECK (read ("compressed", base7 + goto3) == old);
    CHECK (read ("compressed", base7) == old);
    // one thing wrong at a time
    CHECK (read ("compressed", base6 + goto3) == old);
    CHECK (read ("compressed", base7 + goto2) == old);
    CHECK (read ("compressed", base6) == old);
    CHECK (read ("compressed", goto2) == old);
    // no number of nonterminals
    CHECK (xtxError ("<parser table=\"compressed\" recovery=\"true\" parseerror=\"true\" "
                     "ignore=\"false\" capture=\"false\" baseadd=\"4\"><stats states=\"3\"/>" +
                     base6 + goto2 + "</parser>") == old);
    // Nonterminals that no rule uses can make the sizes the same: 3 nonterminals here, for 3 states
    // or for 2 and the end mark of the old tables. Their defaults are rows, which come after the
    // states, and never states.
    auto same = [] (const std::string& states, const std::string& defaults)
    {
        return xtxError ("<parser table=\"compressed\" recovery=\"true\" parseerror=\"true\" "
                         "ignore=\"false\" capture=\"false\" baseadd=\"4\">" +
                         states +
                         "<array name=\"base\" size=\"7\" min=\"0\" max=\"0\">0 0 0 0 0 0 0</array>"
                         "<array name=\"gotodefault\" size=\"3\" min=\"-1\" max=\"6\">" +
                         defaults + "</array></parser>");
    };
    const std::string states3 = "<stats states=\"3\" nonterminals=\"3\"/>";
    CHECK (same (states3, "0 1 2") == "");
    CHECK (same (states3, "0 1 3") == old);
    CHECK (same (states3, "6 0 0") == old);
    CHECK (same (states3, "0 -1 0") == old);
    CHECK (same ("<stats states=\"2\" nonterminals=\"3\"/>", "6 4 6") == old);
    // no number of states
    CHECK (same ("<stats nonterminals=\"3\"/>", "0 0 0") == old);
    // the ecs table has no such arrays
    CHECK (read ("ecs", "") == "");
}

TEST_CASE ("positionInString")
{
    // "a\tb" at column 10: a at 11, the \t escape at 12, b at 14, the closing quote at 15
    model::StringValue v = stringValue ({"\"a\\tb\""});
    CHECK (v.text == "a\tb");
    CHECK (at (v, 0) == "g.hpp:3:11");
    CHECK (at (v, 1) == "g.hpp:3:12");
    CHECK (at (v, 2) == "g.hpp:3:14");
    CHECK (at (v, 3) == "g.hpp:3:15");

    // escapes that give several bytes, or take several characters
    v = stringValue ({"u8\"\\u00e9\\x41\\101\""});
    CHECK (at (v, 0) == "g.hpp:3:13");
    CHECK (at (v, 1) == "g.hpp:3:13");
    CHECK (at (v, 2) == "g.hpp:3:19");
    CHECK (at (v, 3) == "g.hpp:3:23");
    CHECK (at (v, 4) == "g.hpp:3:27");

    // a raw string over two lines
    v = stringValue ({"R\"x(ab\ncd)x\""});
    CHECK (v.text == "ab\ncd");
    CHECK (at (v, 0) == "g.hpp:3:14");
    CHECK (at (v, 2) == "g.hpp:3:16");
    CHECK (at (v, 3) == "g.hpp:4:1");
    CHECK (at (v, 5) == "g.hpp:4:3");

    // adjacent strings: "ab" "c" with the second at column 15
    v = stringValue ({"\"ab\"", "\"c\""});
    CHECK (at (v, 1) == "g.hpp:3:12");
    CHECK (at (v, 2) == "g.hpp:3:16");
    CHECK (at (v, 3) == "g.hpp:3:17");
}

TEST_CASE ("patternForXcc")
{
    std::vector<std::size_t> toText;
    CHECK (xcc::patternForXcc ("[ \t\r\n]\x01\x7f"
                               "a",
                               &toText) == "[ \\t\\r\\n]\\x01\\x7Fa");
    CHECK (toText ==
           std::vector<std::size_t>{0, 1, 2, 2, 3, 3, 4, 4, 5, 6, 6, 6, 6, 7, 7, 7, 7, 8, 9});
    CHECK (xcc::patternForXcc ("<a&b>", nullptr) == "<a&b>");

    // an escaped control character is the character: the backslash becomes the escape's own
    CHECK (xcc::patternForXcc ("a\\\tb", &toText) == "a\\tb");
    CHECK (toText == std::vector<std::size_t>{0, 1, 2, 3, 4});
    CHECK (xcc::patternForXcc ("[^\\\n]", nullptr) == "[^\\n]");
    CHECK (xcc::patternForXcc ("\\\x01", &toText) == "\\x01");
    CHECK (toText == std::vector<std::size_t>{0, 1, 1, 1, 2});
    // XML cannot have U+FFFE and U+FFFF, but it can have the characters around them
    CHECK (xcc::patternForXcc ("a\xEF\xBF\xBF"
                               "b",
                               &toText) == "a\\uffffb");
    CHECK (toText == std::vector<std::size_t>{0, 1, 1, 1, 1, 1, 1, 4, 5});
    CHECK (xcc::patternForXcc ("\\\xEF\xBF\xBE", &toText) == "\\ufffe");
    CHECK (toText == std::vector<std::size_t>{0, 1, 1, 1, 1, 1, 4});
    CHECK (xcc::patternForXcc ("\xEF\xBF\xBD\xF0\x90\x80\x80", nullptr) ==
           "\xEF\xBF\xBD\xF0\x90\x80\x80");
    // after an even number of backslashes it is not escaped: the backslashes stay
    CHECK (xcc::patternForXcc ("a\\\\\tb", nullptr) == "a\\\\\\tb");
    CHECK (xcc::patternForXcc ("\\\\\\\t", nullptr) == "\\\\\\t");
}
