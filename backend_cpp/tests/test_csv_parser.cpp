#include <gtest/gtest.h>

#include "parsers/CsvFileParser.hpp"

#include <string>
#include <vector>

using namespace searcher;

namespace {
    
struct Case{ std::string text; std::vector<std::string> expectedResult;};

const std::vector<Case> cases = {
    //basic behaviour
    {"Jan,Kowalski;20", {"jan", "kowalski","20"}},
    {"imie,nazwisko;wiek\nJan;Kowalski;20\nAnna;Nowak;32", {"imie", "nazwisko", "wiek", "jan", "kowalski", "20", "anna", "nowak", "32"}},
    {"JAN;KoWaLsKi",{"jan", "kowalski"}},
    //edge cases in seperators
    {"Jan,,Kowalski;;;20",{"jan", "kowalski", "20"}},
    {",Jan",{"jan"}},
    {" Jan ; Kowalski ",{"jan", "kowalski"}},
    {"Jan;Kowalski\r\nAnna;Nowak\r\n",{"jan","kowalski","anna","nowak"}},
    {"Jan\tKowalski\t20",{"jan","kowalski","20"}},
    //special characters inside values
    {"product;price\nC++ Primer;59.99",{"product","price","c++","primer","59","99"}},
    {"id;file_name\n1;raport_2024.txt",{"id","file_name","1","raport_2024","txt"}},
    {"email;tel\njan@mail.com;+48-600-100-200",{"email","tel","jan","mail","com","+48","600","100","200"}},
    {"\"Kowalski, Jan\";20",{"kowalski","jan","20"}},
    //empty
    {"",{}},
    {",;,;,;",{}}
};
}
TEST(CsvFileParserTest,TokenizesAllCases){
    std::vector<std::string> words;
    for (int i=0;i<cases.size();i++){
        words = CsvFileParser::tokenizeText(cases[i].text);
        EXPECT_EQ(words,cases[i].expectedResult) << "input: "<<cases[i].text;
    }
}

TEST(CsvFileParserTest,ExtractReturnEmptyForMissingFiles){
    std::string path = "/no/such/file.csv";
    CsvFileParser parser;
    std::vector<std::string> result = parser.extractWords(path);
    EXPECT_TRUE(result.empty());
}


