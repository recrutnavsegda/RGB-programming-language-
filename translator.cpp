#include <iostream>
#include <fstream>
#include <vector>
#include <string>

using namespace std;

int main() {
    ifstream in("program.ppm");
    string magic;
    int w = 0, h = 0, maxval = 0;
    in >> magic >> w >> h >> maxval;

    int total = w * h;
    vector<int> r(total), g(total), b(total);
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            int i = y * w + x;
            in >> r[i] >> g[i] >> b[i];
        }
    }

    ofstream out("out.cpp");
    out << "#include <iostream>\n";
    out << "#include <vector>\n";
    out << "using namespace std;\n";
    out << "int main() {\n";
    out << "vector<int> st;\n";
    out << "int x = 0;\n";
    out << "char c = 0;\n";

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            int i = y * w + x;
            out << "L_" << y << "_" << x << ":\n";
            if (r[i] == 0) {
            } else if (r[i] == 1) {
                out << "if (cin.get(c)) st.push_back((unsigned char)c); else st.push_back(0);\n";
            } else if (r[i] == 2) {
                out << "if (!st.empty()) { x = st.back(); st.pop_back(); } else x = 0;\n";
                out << "cout << (char)x;\n";
            } else if (r[i] == 3) {
                out << "if (st.empty()) st.push_back(" << (g[i] % 256) << ");\n";
                out << "else st.back() = (st.back() + " << g[i] << ") % 256;\n";
            } else if (r[i] == 4) {
                out << "if (st.empty()) st.push_back((256 - " << (g[i] % 256) << ") % 256);\n";
                out << "else st.back() = (st.back() - " << (g[i] % 256) << " + 256) % 256;\n";
            } else if (r[i] == 5) {
                int tx = g[i];
                int ty = b[i];
                if (tx >= 0 && tx < w && ty >= 0 && ty < h) {
                    out << "goto L_" << ty << "_" << tx << ";\n";
                } else {
                    out << "return 0;\n";
                }
            } else if (r[i] == 6) {
                out << "if ((int)st.size() > " << g[i] << ") st.push_back(st[st.size() - 1 - " << g[i] << "]);\n";
                out << "else st.push_back(0);\n";
            }
        }
    }

    out << "return 0;\n";
    out << "}\n";
    return 0;
}