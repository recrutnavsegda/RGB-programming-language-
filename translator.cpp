#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cctype>
#include <limits>
#include <stdexcept>

bool nextToken(std::istream& in, std::string& tok) {
    tok.clear();
    char ch;
    while (in.get(ch)) {
        if (ch == '#') {
            in.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            if (!tok.empty()) return true;
        } else if (std::isspace(static_cast<unsigned char>(ch))) {
            if (!tok.empty()) return true;
        } else {
            tok.push_back(ch);
        }
    }
    return !tok.empty();
}

bool parseStrictInt(const std::string& s, int& outVal) {
    if (s.empty()) return false;
    try {
        size_t pos = 0;
        long long val = std::stoll(s, &pos, 10);
        if (pos != s.size()) return false;
        if (val < std::numeric_limits<int>::min() || val > std::numeric_limits<int>::max()) return false;
        outVal = static_cast<int>(val);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

int main(int argc, char* argv[]) {
    std::string inputPath = (argc > 1) ? argv[1] : "program.ppm";
    std::string outputPath = (argc > 2) ? argv[2] : "out.cpp";

    std::ifstream in(inputPath, std::ios::binary);
    if (!in) {
        std::cerr << "Error: cannot open input file '" << inputPath << "'\n";
        return 1;
    }

    std::string magic, wStr, hStr, maxStr;
    if (!nextToken(in, magic) || magic != "P3" ||
        !nextToken(in, wStr) || !nextToken(in, hStr) || !nextToken(in, maxStr)) {
        std::cerr << "Error: invalid or unsupported PPM P3 header\n";
        return 1;
    }

    int w = 0, h = 0, maxval = 0;
    if (!parseStrictInt(wStr, w) || !parseStrictInt(hStr, h) || !parseStrictInt(maxStr, maxval)) {
        std::cerr << "Error: non-integer values in PPM header\n";
        return 1;
    }

    if (w <= 0 || h <= 0 || maxval <= 0 || maxval > 65535) {
        std::cerr << "Error: invalid image dimensions or maxval (expected 1..65535)\n";
        return 1;
    }

    long long totalLL = static_cast<long long>(w) * static_cast<long long>(h);
    if (totalLL > 100000000LL) {
        std::cerr << "Error: image dimensions exceed maximum supported pixel count\n";
        return 1;
    }

    size_t total = static_cast<size_t>(totalLL);
    std::vector<int> r(total), g(total), b(total);
    std::string rTok, gTok, bTok;

    bool usesTmp = false;
    bool usesInput = false;

    for (size_t i = 0; i < total; i++) {
        if (!nextToken(in, rTok) || !nextToken(in, gTok) || !nextToken(in, bTok)) {
            std::cerr << "Error: unexpected EOF while reading pixel data\n";
            return 1;
        }
        int rv = 0, gv = 0, bv = 0;
        if (!parseStrictInt(rTok, rv) || !parseStrictInt(gTok, gv) || !parseStrictInt(bTok, bv)) {
            std::cerr << "Error: invalid pixel token at index " << i << "\n";
            return 1;
        }
        if (rv < 0 || rv > maxval || gv < 0 || gv > maxval || bv < 0 || bv > maxval) {
            std::cerr << "Error: pixel value out of [0, " << maxval << "] range at index " << i << "\n";
            return 1;
        }
        r[i] = rv;
        g[i] = gv;
        b[i] = bv;

        if (r[i] == 1) usesInput = true;
        if (r[i] == 2 || r[i] == 9) usesTmp = true;
    }

    std::string extraTok;
    if (nextToken(in, extraTok)) {
        std::cerr << "Error: trailing data found after expected pixel count\n";
        return 1;
    }

    std::ofstream out(outputPath);
    if (!out) {
        std::cerr << "Error: cannot create output file '" << outputPath << "'\n";
        return 1;
    }

    out << "#include <iostream>\n";
    out << "#include <vector>\n\n";
    out << "int main() {\n";
    out << "    std::vector<int> st;\n";
    if (usesTmp) out << "    int tmp = 0;\n";
    if (usesInput) out << "    char c = 0;\n";
    out << "\n";

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            size_t i = static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x);
            int op = r[i];
            int arg1 = ((g[i] % 256) + 256) % 256;

            out << "L_" << y << "_" << x << ": ;\n";

            if (op == 1) {
                out << "    if (std::cin.get(c)) st.push_back(static_cast<unsigned char>(c));\n";
                out << "    else st.push_back(0);\n";
            } else if (op == 2) {
                out << "    if (!st.empty()) { tmp = st.back(); st.pop_back(); } else tmp = 0;\n";
                out << "    std::cout << static_cast<char>(tmp);\n";
            } else if (op == 3) {
                out << "    if (st.empty()) st.push_back(" << arg1 << ");\n";
                out << "    else st.back() = (st.back() + " << arg1 << ") % 256;\n";
            } else if (op == 4) {
                out << "    if (st.empty()) st.push_back(" << ((256 - arg1) % 256) << ");\n";
                out << "    else st.back() = (st.back() - " << arg1 << " + 256) % 256;\n";
            } else if (op == 5) {
                int tx = g[i];
                int ty = b[i];
                if (tx >= 0 && tx < w && ty >= 0 && ty < h) {
                    out << "    goto L_" << ty << "_" << tx << ";\n";
                } else {
                    out << "    return 0;\n";
                }
            } else if (op == 6) {
                int depth = g[i];
                out << "    if (static_cast<int>(st.size()) > " << depth << ") st.push_back(st[st.size() - 1 - " << depth << "]);\n";
                out << "    else st.push_back(0);\n";
            } else if (op == 7) {
                out << "    st.push_back(" << arg1 << ");\n";
            } else if (op == 8) {
                out << "    if (!st.empty()) st.pop_back();\n";
            } else if (op == 9) {
                int tx = g[i];
                int ty = b[i];
                out << "    if (!st.empty()) { tmp = st.back(); st.pop_back(); } else tmp = 0;\n";
                if (tx >= 0 && tx < w && ty >= 0 && ty < h) {
                    out << "    if (tmp == 0) goto L_" << ty << "_" << tx << ";\n";
                } else {
                    out << "    if (tmp == 0) return 0;\n";
                }
            }
        }
    }

    out << "\n    return 0;\n";
    out << "}\n";

    out.flush();
    if (!out.good()) {
        std::cerr << "Error: failed while writing to '" << outputPath << "'\n";
        return 1;
    }

    return 0;
}
