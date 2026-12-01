#include "json.hpp"
#include <charconv>
#include <cctype>
#include <limits>
#include <stdexcept>

namespace ssd::json {
const Value& Value::at(const std::string& k) const {
    static const Value empty{};
    if (kind != Object) return empty;
    auto it = object.find(k); return it == object.end() ? empty : it->second;
}
const Value& Value::at(std::size_t i) const {
    static const Value empty{};
    return kind == Array && i < array.size() ? array[i] : empty;
}
std::optional<std::string> Value::str() const {
    if (kind == String || kind == Number) return scalar;
    return std::nullopt;
}
std::optional<std::uint64_t> Value::u64() const {
    if (kind != Number && kind != String) return std::nullopt;
    std::uint64_t value = 0;
    auto [end, ec] = std::from_chars(scalar.data(), scalar.data()+scalar.size(), value);
    if (ec != std::errc{} || end != scalar.data()+scalar.size()) return std::nullopt;
    return value;
}
std::optional<std::int64_t> Value::i64() const {
    if (kind != Number && kind != String) return std::nullopt;
    std::int64_t value = 0;
    auto [end, ec] = std::from_chars(scalar.data(), scalar.data()+scalar.size(), value);
    if (ec != std::errc{} || end != scalar.data()+scalar.size()) return std::nullopt;
    return value;
}
namespace {
struct Parser {
    const std::string& s; std::size_t i{0}; std::string error;
    void ws() { while (i < s.size() && (s[i]==' '||s[i]=='\t'||s[i]=='\r'||s[i]=='\n')) ++i; }
    bool fail(const char* why) { error = why; return false; }
    static void utf8(std::string& out, unsigned cp) {
        if (cp < 0x80) out += char(cp);
        else if (cp < 0x800) { out += char(0xc0|(cp>>6)); out += char(0x80|(cp&63)); }
        else if (cp < 0x10000) { out += char(0xe0|(cp>>12)); out += char(0x80|((cp>>6)&63)); out += char(0x80|(cp&63)); }
        else { out += char(0xf0|(cp>>18)); out += char(0x80|((cp>>12)&63)); out += char(0x80|((cp>>6)&63)); out += char(0x80|(cp&63)); }
    }
    bool hex4(unsigned& v) {
        if (i+4 > s.size()) return fail("truncated unicode escape");
        v = 0;
        for (int j=0;j<4;++j) { char c=s[i++]; unsigned d = c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:999; if (d>15) return fail("bad unicode escape"); v=(v<<4)|d; }
        return true;
    }
    bool string(std::string& out) {
        if (i>=s.size()||s[i++]!='"') return fail("expected quote");
        while (i<s.size()) {
            unsigned char c=static_cast<unsigned char>(s[i++]);
            if (c=='"') return true;
            if (c < 0x20) return fail("control character in string");
            if (c!='\\') { out += char(c); continue; }
            if (i>=s.size()) return fail("truncated escape");
            char e=s[i++];
            switch(e) {
                case '"': out+='"';break; case '\\':out+='\\';break; case '/':out+='/';break;
                case 'b':out+='\b';break;case 'f':out+='\f';break;case 'n':out+='\n';break;
                case 'r':out+='\r';break;case 't':out+='\t';break;
                case 'u': {
                    unsigned a; if(!hex4(a)) return false;
                    if (a>=0xd800 && a<=0xdbff) {
                        if (i+2>s.size()||s[i++]!='\\'||s[i++]!='u') return fail("missing low surrogate");
                        unsigned b; if(!hex4(b)||b<0xdc00||b>0xdfff) return fail("invalid low surrogate");
                        a=0x10000+((a-0xd800)<<10)+(b-0xdc00);
                    } else if(a>=0xdc00&&a<=0xdfff) return fail("lone low surrogate");
                    utf8(out,a);break;
                }
                default:return fail("bad escape");
            }
        }
        return fail("unterminated string");
    }
    bool value(Value& out, int depth) {
        if (depth>64) return fail("JSON nesting limit");
        ws(); if(i>=s.size()) return fail("unexpected end");
        char c=s[i];
        if (c=='{') {
            out.kind=Value::Object; ++i; ws(); if(i<s.size()&&s[i]=='}'){++i;return true;}
            while (i<s.size()) {
                ws();std::string k;if(!string(k)) return false;
                ws();if(i>=s.size()||s[i++]!=':')return fail("missing colon");
                Value v;if(!value(v,depth+1))return false;
                out.object.insert_or_assign(std::move(k),std::move(v));
                ws();if(i<s.size()&&s[i]=='}'){++i;return true;}
                if(i>=s.size()||s[i++]!=',')return fail("expected comma or }");
            }
            return fail("unterminated object");
        }
        if(c=='['){out.kind=Value::Array;++i;ws();if(i<s.size()&&s[i]==']'){++i;return true;}
            while(i<s.size()){Value v;if(!value(v,depth+1))return false;out.array.push_back(std::move(v));
                ws();if(i<s.size()&&s[i]==']'){++i;return true;}if(i>=s.size()||s[i++]!=',')return fail("expected comma or ]");}
            return fail("unterminated array");}
        if(c=='"'){out.kind=Value::String;return string(out.scalar);}
        for(auto [lit,kind]: {std::pair{"true",Value::Bool}, {"false",Value::Bool}, {"null",Value::Null}}){
            std::size_t n=std::char_traits<char>::length(lit);
            if(s.compare(i,n,lit)==0){i+=n;out.kind=kind;if(kind==Value::Bool)out.scalar=lit;return true;}
        }
        out.kind=Value::Number;std::size_t start=i;
        if(s[i]=='-')++i;
        if(i>=s.size())return fail("invalid number");
        if(s[i]=='0')++i;
        else {if(!std::isdigit(static_cast<unsigned char>(s[i])))return fail("invalid number"); while(i<s.size()&&std::isdigit(static_cast<unsigned char>(s[i])))++i;}
        if(i<s.size()&&s[i]=='.'){++i;std::size_t p=i;while(i<s.size()&&std::isdigit(static_cast<unsigned char>(s[i])))++i;if(i==p)return fail("invalid fraction");}
        if(i<s.size()&&(s[i]=='E'||s[i]=='e')){++i;if(i<s.size()&&(s[i]=='-'||s[i]=='+'))++i;std::size_t p=i;while(i<s.size()&&std::isdigit(static_cast<unsigned char>(s[i])))++i;if(i==p)return fail("invalid exponent");}
        out.scalar=s.substr(start,i-start);return true;
    }
};
}
std::optional<Value> parse(const std::string& s,std::string* error){
    if(s.size()>4*1024*1024){if(error)*error="JSON exceeds 4 MiB";return std::nullopt;}
    Parser p{s,0,{}}; Value v;
    if(!p.value(v,0)){if(error)*error=p.error;return std::nullopt;}
    p.ws();if(p.i!=s.size()){if(error)*error="trailing JSON data";return std::nullopt;}
    return v;
}
}
