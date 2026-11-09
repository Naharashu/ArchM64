#include "assembly.h"
#include <bit>
#include <cstdint>
#include <string>

std::unordered_map<std::string, uint64_t> labels;
std::unordered_set<std::string> extern_labels;
std::unordered_map<std::string, std::string> opcodes = {
    {"noop", "0x00"},
    {"mv", "0x01"},
    {"mv8", "0x37"},
    {"mv16", "0x38"},
    {"mv32", "0x39"},
    {"add", "0x02"},
    {"sub", "0x03"},
    {"mul", "0x04"},
    {"div", "0x05"},
    {"imul", "0x06"},
    {"idiv", "0x07"},
    {"xor", "0x08"},
    {"and", "0x09"},
    {"or", "0x0A"},
    {"shl", "0x0B"},
    {"shr", "0x0C"},
    {"jmp", "0x0D"},
    {"cmp", "0x0E"},
    {"jz", "0x0F"},
    {"jnz", "0x10"},
    {"jc", "0x11"},
    {"jnc", "0x12"},
    {"store", "0x13"},
    {"ldm", "0x14"},
    {"jl", "0x15"},
    {"jle", "0x16"},
    {"jb", "0x17"},
    {"jbe", "0x18"},
    {"jmpr", "0x19"},
    {"push", "0x1A"},
    {"pop", "0x1B"},
    {"call", "0x1C"},
    {"ret", "0x1D"},
    {"fadd", "0x1E"},
    {"fsub", "0x1F"},
    {"fmul", "0x20"},
    {"fdiv", "0x21"},
    {"copy", "0x22"},
    {"swap", "0x23"},
    {"fma", "0x24"},
    {"ltf", "0x25"},
    {"ftl", "0x26"},
    {"not", "0x27"},
    {"ror", "0x28"},
    {"rol", "0x29"},
    {"arx", "0x2A"},
    {"storx", "0x2B"},
    {"ldmx", "0x2C"},
    {"ldzero", "0x2D"},
    {"rinb", "0x2E"},
    {"woutb", "0x2F"},
    {"neg", "0x30"},
    {"inc", "0x31"},
    {"dec", "0x32"},
    {"bcall", "0x34"},
    {"sevt", "0x35"},
    {"eret", "0x36"},
    {"lea", "0x3A"},
    {"setpte", "0x3B"},
    {"vaddqw", "0xFE33"},
    {"vsubqw", "0xFE34"},
    {"vdivqw", "0xFE35"},
    {"vmulqw", "0xFE36"},
    {"vcmp", "0xFE37"},
    {"vshlqw", "0xFE38"},
    {"vshrqw", "0xFE39"},
    {"vxor", "0xFE3A"},
    {"vand", "0xFE3B"},
    {"vor", "0xFE3C"},
    {"vcopy", "0xFE3D"},
    {"vswap", "0xFE3E"},
    {"vmvqw", "0xFE3F"},
    {"vmvdw", "0xFE40"},
    {"vmvw", "0xFE41"},
    {"vmv", "0xFE42"},
    {"vmvsp", "0xFE43"},
    {"vmvdp", "0xFE44"},
    {"vmvmxqw", "0xFE45"},
    {"vmvlqw", "0xFE46"},
    {"vnot", "0xFE47"},
    {"vadddw", "0xFE48"},
    {"vsubdw", "0xFE49"},
    {"vdivdw", "0xFE4A"},
    {"vmuldw", "0xFE4B"},
    {"vaddw", "0xFE4C"},
    {"vsubw", "0xFE4D"},
    {"vdivw", "0xFE4E"},
    {"vmulw", "0xFE4F"},
    {"vadd", "0xFE50"},
    {"vsub", "0xFE51"},
    {"vdiv", "0xFE52"},
    {"vmul", "0xFE53"},
    {"vaddsp", "0xFE54"},
    {"vsubsp", "0xFE55"},
    {"vdivsp", "0xFE56"},
    {"vmulsp", "0xFE57"},
    {"vadddp", "0xFE58"},
    {"vsubdp", "0xFE59"},
    {"vdivdp", "0xFE5A"},
    {"vmuldp", "0xFE5B"},
    {"vstregqw", "0xFE5C"},
    {"ext", "0xFE"},
    {"hlt", "0xFF"},
};

static bool is_vreg_name(const std::string &id)
{
    if (id.size() < 3)
        return false;
    if ((id[0] != 'v' && id[0] != 'V') || (id[1] != 'r' && id[1] != 'R'))
        return false;
    return std::all_of(id.begin() + 2, id.end(), ::isdigit);
}

static bool register_number(const std::string &id, std::string &number)
{
    if (id.size() == 2 && (id[0] == 'A' || id[0] == 'a') && id[1] >= '0' && id[1] <= '5')
    {
        number = std::to_string(32 + id[1] - '0');
        return true;
    }
    if (id.size() < 2 || (id[0] != 'R' && id[0] != 'r') ||
        !std::all_of(id.begin() + 1, id.end(), ::isdigit))
        return false;
    number = id.substr(1);
    return true;
}

static bool is_DuoV_opcode_value(const std::string &value)
{
    static const std::unordered_set<std::string> DuoV_values = {
        "0xFE33", "0xFE34", "0xFE35", "0xFE36", "0xFE37", "0xFE38", "0xFE39",
        "0xFE3A", "0xFE3B", "0xFE3C", "0xFE3D", "0xFE3E", "0xFE3F", "0xFE40",
        "0xFE41", "0xFE42", "0xFE43", "0xFE44", "0xFE45"
    };
    return DuoV_values.contains(value);
}

bool lexer::is_opcode(const std::string &id)
{
    return opcodes.contains(id);
}


std::string lexer::preprocessor(const std::string &fname)
{
    std::string res;
    std::string line;
    if (use_entry0)
    {
        const char *home = std::getenv("HOME");
        std::ifstream entry0;
        if (home)
            entry0.open(std::string{home} + "/.local/bin/include_archm64/entry0.asm");
        if (!entry0.is_open())
        {
            entry0.clear();
            entry0.open("vm_include/entry0.asm");
        }
        if (!entry0.is_open())
            throw assembly_error("[Error - preprocessor]: unable to open entry0.asm\n");
        while (std::getline(entry0, line))
        {
            res += line + '\n';
        }
    }
    line = "";
    std::string finame = std::filesystem::path(fname).lexically_normal().string();
    if (included.contains(finame))
        return "";
    included.insert(finame);
    std::ifstream f(finame);
    if (!f.is_open())
        throw assembly_error("[Error - assembly]: file '" + finame + "' doesnt exitst\n");
    auto trim = [](std::string &s) {
        size_t start = s.find_first_not_of(" \t\r\n");
        size_t end = s.find_last_not_of(" \t\r\n");

        if (start == std::string::npos)
        {
            s.clear();
            return;
        }

        s = s.substr(start, end - start + 1);
    };

    auto split = [](const std::string &s)
    {
        std::vector<std::string> res;
        std::istringstream iss(s);
        std::string word;
        while (iss >> word)
        {
            res.push_back(word);
        }
        return res;
    };
    while (std::getline(f, line))
    {
        if (auto pos = line.find(';'); pos != std::string::npos)
            line = line.substr(0, pos);
        if (line.rfind("#ifdef", 0) == 0)
        {
            std::string name = line.substr(6);
            trim(name);
            active_stack.push_back(active);
            active = active && defined.contains(name);
        }
        else if (line.rfind("#ifndef", 0) == 0)
        {
            std::string name = line.substr(7);
            trim(name);
            active_stack.push_back(active);
            active = active && !defined.contains(name);
        }
        else if (line.rfind("#ifeq", 0) == 0)
        {
            std::string str = line.substr(5);
            auto parts = split(str);
            bool eq = false;
            if (parts.size() >= 2) {
                std::string val1 = defined.contains(parts[0]) ? defined[parts[0]] : parts[0];
                std::string val2 = defined.contains(parts[1]) ? defined[parts[1]] : parts[1];
                eq = (val1 == val2);
            }
            active_stack.push_back(active);
            active = active && eq;
        }
        else if (line.rfind("#ifneq", 0) == 0)
        {
            std::string str = line.substr(6);
            auto parts = split(str);
            bool eq = false;
            if (parts.size() >= 2) {
                std::string val1 = defined.contains(parts[0]) ? defined[parts[0]] : parts[0];
                std::string val2 = defined.contains(parts[1]) ? defined[parts[1]] : parts[1];
                eq = (val1 != val2);
            }
            active_stack.push_back(active);
            active = active && eq;
        }
        else if (line.rfind("#else", 0) == 0)
        {
            if (active_stack.empty())
                throw assembly_error("[Error - preprocessor]: unexpected #else\n");
            active = active_stack.back() && !active;
        }
        else if (line.rfind("#endif", 0) == 0)
        {
            if (active_stack.empty())
                throw assembly_error("[Error - preprocessor]: unexpected #endif\n");
            active = active_stack.back();
            active_stack.pop_back();
        }
        else if (active)
        {
            if (line.rfind("#include", 0) == 0)
            {
                std::string include = line.substr(8);
                trim(include);
                include.erase(0, include.find_first_not_of(" \t"));

                res += preprocessor(include);
            }
            else if (line.rfind("#define", 0) == 0)
            {
                std::string def = line.substr(7);
                std::string name;
                std::string val;
                bool name_seen = false;
                bool val_seen = false;
                for (uint32_t i = 0; i < def.size();)
                {
                    uint8_t c = def[i];
                    if ((is_letter(c) || c == '_'))
                    {
                        while (i < def.size() && (is_letter(def[i]) || is_int(def[i]) || def[i] == '_'))
                        {
                            name.push_back(def[i]);
                            i++;
                        }
                        name_seen = true;
                    }
                    else if (is_int(c))
                    {
                        if (!name_seen)
                        {
                            throw assembly_error("[Error - preprocessor]: expected NAME for macro(e.g #define ERROR "
                                                 "1), but got immediate\n");
                        }
                        while (i < def.size())
                        {
                            val.push_back(def[i]);
                            i++;
                        }
                        val_seen = true;
                        defined[name] = val;
                        break;
                    }
                    else
                        i++;
                }
                if ((!val_seen) && name_seen)
                    defined[name] = "1";
                else if (!val_seen && !name_seen)
                    throw assembly_error("[Error - preprocessor]: expected NAME for macro(e.g. #define DEBUG)\n");
            }
            else if (line.rfind("#undef", 0) == 0)
            {
                std::string macro_name = line.substr(6);
                trim(macro_name);
                if (defined.contains(macro_name))
                    defined.erase(defined.find(macro_name));
            }
            else if (line.rfind("#warn", 0) == 0)
            {
                std::string msg = line.substr(5);
                trim(msg);
                msg.erase(0, msg.find_first_not_of(" \t"));
                std::cerr << "[Warning]: " << msg << '\n';
            }
            else if (line.rfind("#error", 0) == 0)
            {
                std::string msg = line.substr(6);
                trim(msg);
                msg.erase(0, msg.find_first_not_of(" \t"));
                throw assembly_error("[Error - preprocessor]: " + msg + '\n');
            }
            else if (line.rfind("#extern", 0) == 0)
            {
                std::string name = line.substr(7);
                trim(name);
                name.erase(0, name.find_first_not_of(" \t"));
                labels[name] = 0;
                extern_labels.emplace(name);
            }
            else
                res += line + '\n';
        }
    }
    return res;
}
void lexer::collect_labels()
{
    uint64_t address = 0;
    for (uint64_t i = 0; i < code.size();)
    {
        uint8_t c = code[i];
        if (is_letter(c) || c == '_')
        {
            std::string id;
            while (i < code.size() && (is_letter(code[i]) || is_int(code[i]) || code[i] == '_' || code[i] == ':'))
            {
                id.push_back(code[i]);
                i++;
            }
            if (!id.empty() && id.back() == ':')
            {
                id.pop_back();
                labels.insert_or_assign(id, address);
            }
            else if (is_opcode(id))
            {
                if(id=="mv8") {
                    i+=3;
                    address+=3;
                    continue;
                }
                else if(id=="mv16") {
                    i+=4;
                    address+=4;
                    continue;
                }
                else if(id=="mv32") {
                    i+=6;
                    address+=6;
                    continue;
                }
                address++;
            }
            else if (is_vreg_name(id))
            {
                address++;
            }
            else if (std::string register_id; register_number(id, register_id))
            {
                address++;
            }
            else
            {
                address += 8;
            }
        }
        else if (is_int(c))
        {
            while (i < code.size() && (is_int(code[i])||code[i]=='.'||code[i]=='f'))
            {
                i++;
            }
            address += 8;
        }
        else if (c == ';')
        {
            i++;
            while (i < code.size() && code[i] != '\n')
                i++;
        }
        else
            i++;
    }
}
void lexer::lex()
{

    uint64_t l = 0;
    uint16_t c = 0;
    uint64_t addr = 0;
    collect_labels();
    for (uint64_t i = 0; i < code.size();)
    {
        uint8_t s = code[i];
        if (s == ';')
        {
            i++;
            while (i < code.size() && code[i] != '\n')
                i++;
        }
        else if (i < code.size() && s == '\n')
        {
            l++;
            c = 0;
            i++;
        }
        else if (s == '\t' || s == '\r' || s == ' ')
        {
            c++;
            i++;
        }
        else if (is_letter(s) || s == '_')
        {
            std::string id;
            while (i < code.size() && (is_letter(code[i]) || is_int(code[i]) || code[i] == '_' || code[i] == ':'))
            {
                id.push_back(code[i]);
                i++;
                c++;
            }
            if (!id.empty() && id.back() == ':')
            {
                id.pop_back();
                continue;
            }
            if (is_vreg_name(id))
            {
                std::string_view n(id.data() + 2, id.size() - 2);
                lexed.emplace_back(token{REGN, l, c, std::string{n}, addr});
                addr++;
                continue;
            }
            std::string register_id;
            if (register_number(id, register_id))
            {
                lexed.emplace_back(token{REGN, l, c, register_id, addr});
                addr++;
                continue;
            }
            if (id == "include" || id == "define")
            {
                while (i < code.size() && code[i] != '\n')
                {
                    i++;
                    c++;
                }
                continue;
            }
            std::string opcode = opcodes[id];
            if (defined.contains(id))
            {
                std::string val = defined.at(id);
                if(std::all_of(val.begin() + 1, val.end(), ::isdigit)) {
                    lexed.emplace_back(token{INT, l, c, defined.at(val), addr});
                    addr += 8;
                } else if((val[0] == 'R' || val[0] == 'r') && std::all_of(val.begin() + 1, val.end(), ::isdigit)) {
                    lexed.emplace_back(token{REGN, l, c, val.substr(1), addr});
                    addr++;
                } else if(is_opcode(id)) {
                    lexed.emplace_back(token{ID, l, c, opcodes[val], addr});
                    addr++;
                } else {
                    lexed.emplace_back(token{ID, l, c, val, addr});
                    addr++;
                }
                continue;
            }
            if (opcode == "" && !labels.contains(id))
            {
                if(id=="_start"&&!use_entry0) {
                    std::cerr << "[Warning - assembly:" << filename + ':' + std::to_string(l) + ':' +
                                     std::to_string(c) + "]: not found entry point _start in code, use -fno-entry0 to silent this warning\n";
                }
                else throw assembly_error("[Error - assembly:" + filename + ':' + std::to_string(l) + ':' +
                                     std::to_string(c) + "]: unknown symbol '" + id + "' found in code\n");
            }
            if (opcode == "")
            {
                lexed.emplace_back(token{LABEL, l, c, id, addr});
                addr += 8;
                continue;
            }
            lexed.emplace_back(token{ID, l, c, opcode, addr});
            addr++;
        }
        else if (is_int(s) || (s == '-' && i + 1 < code.size() && is_int(code[i + 1])))
        {
            std::string number;
            bool seen_dot=false;
            bool seen_f=false;
            if (s == '-')
            {
                number.push_back('-');
                i++;
                c++;
            }
            while (i < code.size() && (is_int(code[i])||code[i]=='.'||code[i]=='f'))
            {
                if(seen_f) break;
                if(code[i]=='.') {
                    if(!seen_dot) seen_dot = true;
                    else break;
                }
                if(code[i]=='f') seen_f = true;
                number.push_back(code[i]);
                i++;
                c++;
            }
            if(seen_dot) {
                if(seen_f) lexed.emplace_back(token{FLOAT, l, c, number, addr});
                else lexed.emplace_back(token{DOUBLE, l, c, number, addr});
            }
            else lexed.emplace_back(token{INT, l, c, number, addr});
            addr += 8;
        }
        else if (s == ',')
        {
            //lexed.emplace_back(token{COMA, l, c, ""});
            c++;
            i++;
        }
        else
        {
            i++;
            c++;
        }
    }
    lexed.emplace_back(token{EOF_, l, c, "", addr});
}
void assembly::analyze()
{
    if (!opt)
        return;

    auto next_operand = [this](size_t index) {
        while (index < lexed.size() && lexed[index].t == COMA)
            ++index;
        return index;
    };

    for (size_t i = 0; i + 1 < lexed.size(); ++i)
    {
        token current = lexed[i];
        token adjacent = lexed[i + 1];
        size_t next_index = next_operand(i + 1);
        if (next_index >= lexed.size())
            break;
        token next = lexed[next_index];

        if (current.t == ID && adjacent.t == ID && adjacent.line == current.line)
        {
            throw assembly_error("[Error - assembly:" + file + std::to_string(current.line) + ':' +
                                 std::to_string(current.c) + "]: expected register or immediate after '" +
                                 current.val + "', but got '" + adjacent.val + "'\n");
        }
        else if (current.t == INT && adjacent.t == INT)
        {
            throw assembly_error("[Error - assembly:" + file + std::to_string(current.line) + ':' +
                                 std::to_string(current.c) + "]: expected end of instruction, but got '" +
                                 adjacent.val + "'\n");
        }
        else if ((current.val == "0x08" || current.val == "0x03") && next.t == REGN)
        {
            size_t second_index = next_operand(next_index + 1);
            if (second_index < lexed.size() && lexed[second_index].t == REGN &&
                std::stoull(next.val) % 38 == std::stoull(lexed[second_index].val) % 38)
            {
                lexed[i].val = "0x2D";
                lexed[second_index].t = ID;
                lexed[second_index].val = "0x00";
            }
        }
    }
}

std::vector<uint8_t> assembly::compile()
{
    std::string linker_sym_name = file.substr(0, file.size() - 3) + "sym";
    std::ofstream f(linker_sym_name);
    std::string cmd = "rm -f " + linker_sym_name;
    if(no_sym) system(cmd.c_str());
    std::vector<uint8_t> compiled;
    analyze();
    while (indx < lexed.size() && peek().t != EOF_)
    {
        if (lexed[indx].t == ID)
        {
            std::string id = lexed[indx].val;
            if (id == "0xFE")
            {
                compiled.emplace_back(0xFE);
                compiled.emplace_back(0x01);
                consume();
                continue;
            }
            const bool is_bcall_immediate = id == "0x34" && indx + 1 < lexed.size() &&
                                            lexed[indx + 1].t == INT;
            if (is_DuoV_opcode_value(id) && !is_bcall_immediate)
            {
                compiled.emplace_back(0xFE);
                compiled.emplace_back(0x01);
                compiled.emplace_back(std::stoul(id, 0, 16)&0xFF);
                consume();
                continue;
            }
            compiled.emplace_back(std::stoul(id, 0, 16));
            consume();
            continue;
        }
        else if (peek().t == INT)
        {
            if(indx>=2&&lexed[indx-2].val == "0x39") {
                uint32_t val = lexed[indx].val.front() == '-'
                               ? static_cast<uint32_t>(std::stoi(lexed[indx].val))
                               : std::stoi(lexed[indx].val);
                consume();
                std::array<uint8_t, 4> bytes = slice32(val);
                for (auto &x : bytes)
                {
                    compiled.emplace_back(x);
                }
                continue;
            }
            if(indx>=2&&lexed[indx-2].val == "0x38") {
                uint16_t val = lexed[indx].val.front() == '-'
                               ? static_cast<uint16_t>(std::stoi(lexed[indx].val))
                               : std::stoi(lexed[indx].val);
                consume();
                std::array<uint8_t, 2> bytes = slice16(val);
                for (auto &x : bytes)
                {
                    compiled.emplace_back(x);
                }
                continue;
            }
            if(indx>=2&&lexed[indx-2].val == "0x37") {
                uint8_t val = lexed[indx].val.front() == '-'
                               ? static_cast<uint8_t>(std::stoi(lexed[indx].val))
                               : std::stoi(lexed[indx].val);
                consume();
                compiled.emplace_back(val);
                continue;
            }
            uint64_t val = lexed[indx].val.front() == '-'
                               ? static_cast<uint64_t>(std::stoll(lexed[indx].val))
                               : std::stoull(lexed[indx].val);
            consume();
            std::array<uint8_t, 8> bytes = slice64(val);
            for (auto &x : bytes)
            {
                compiled.emplace_back(x);
            }
        } else if(peek().t==FLOAT||peek().t==DOUBLE) {
            uint64_t val = std::bit_cast<uint64_t>(std::stod(lexed[indx].val));
            consume();
            std::array<uint8_t, 8> bytes = slice64(val);
            for (auto &x : bytes)
            {
                compiled.emplace_back(x);
            }
        }
        else if (peek().t == REGN)
        {
            compiled.emplace_back(std::stol(lexed[indx].val) % 38);
            consume();
        }
        else if (peek().t == LABEL)
        {
            std::string id = peek().val;
            if(!no_sym) f << "RELOC " << compiled.size() << ' ' << id << '\n';
            uint64_t val = labels.at(id);
            consume();
            std::array<uint8_t, 8> bytes = slice64(val);
            for (auto &x : bytes)
            {
                compiled.emplace_back(x);
            }
        }
        else if (peek().t == MACRO)
        {
            uint64_t val = stoull(peek().val);
            consume();
            std::array<uint8_t, 8> bytes = slice64(val);
            for (auto &x : bytes)
            {
                compiled.emplace_back(x);
            }
        }
        else
        {
            consume();
        }
    }
    for (auto &x : labels)
    {
        if (!extern_labels.contains(x.first)&&!no_sym)
            f << "EXPORT " << x.first << ' ' << x.second << '\n';
    }
    f.close();
    return compiled;
}
