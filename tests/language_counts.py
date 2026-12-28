#!/usr/bin/env python3
"""The lines of F5 > Models that count slots have a line in a language pack for every count, one as well.

A pack line is found by the whole English text the page shows (creator.inc UiLanguage::display; a help line through
shopui.inc su_help_text). The Models page says one slot in other words than two or more: "1 removed. Restart the game to
free its slot, then import." and "1 slot frees after a restart. Restart the game, then import your file."
(models/browser.inc pendingLine, and the page of Import as character while removals wait). Up to 0.43.1 the Korean pack
had both lines for 2 to 8, and for 1 the words of 2 or more, which the page never shows. So with one removal waiting -
the usual way on from 8/8 - these lines stayed in English.

The real words of the page, the real reading of a pack line and the real help-line lookup, over the packs that come with
the mod: a line a pack has for some count has to be there for each count the page can show.
Run python3 tests/language_counts.py [another tree]."""
import pathlib, subprocess, sys, tempfile

root = pathlib.Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else pathlib.Path(__file__).resolve().parents[1]
src = root / 'source' / 'src'
creator = (src / 'creator.inc').read_text(encoding='utf-8')
shop = (src / 'shopui.inc').read_text(encoding='utf-8')
browser = (src / 'models' / 'browser.inc').read_text(encoding='utf-8')
slots = (src / 'models' / 'slots.hpp').read_text(encoding='utf-8')


def fn(text, head):
    i = text.index(head)
    j = text.index('{', i)
    d = 0
    for k in range(j, len(text)):
        d += text[k] == '{'
        d -= text[k] == '}'
        if d == 0:
            return text[i:k + 1]
    raise SystemExit('unbalanced ' + head)


def line(text, head):
    i = text.index(head)
    return text[text.rfind('\n', 0, i) + 1:text.index('\n', i) + 1]


# where the page's words go: a help line of the page is a row of help, drawn through su_help_text
assert 'auto help=[&](const string& s){cc_row(v,4,s);};' in browser, 'the page writes help lines'
assert 'cc_w(su_help_text(r.text), false)' in shop, 'a help line is drawn through su_help_text'
# the waiting removals at 8/8 on the page, and under Import as character
assert 'if(waiting)help(pendingLine(full()));' in browser
assert 'pendingCount()>0?pendingLine(true)' in line(browser, 'string fullHelp(){')
assert 'help(fullHelp());' in browser

code = r'''
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <string>
#include <unordered_map>
#include <vector>
using std::string;

// a pack's words, each line as UiLanguage::read hands it on (creator.inc)
struct UiLanguage {
    std::unordered_map<std::string,std::string> labels;
''' + fn(creator, 'void add(std::string line) {') + '\n' + \
    fn(creator, 'const std::string& display(const std::string& original) const {') + r'''
} g_ui_language;
''' + fn(shop, 'std::string su_help_text(const std::string& t)\n{') + r'''

// what the Models page reads its counts from (models/browser.inc State, models/slots.hpp Scan)
struct Scan {
    int used = 0, pending = 0;
    bool valid = true;
''' + line(slots, 'int freeAfterRestart()const{') + r'''};
struct Card { string title; };
struct Page { int slotsUsed = 0; std::vector<Card> cards; };
struct State { Scan slots; Page page; int selected = -1; bool fromLocal = true; } b;
''' + line(browser, 'bool full(){') + line(browser, 'int pendingCount(){') + \
    fn(browser, 'string pendingLine(bool importing){') + '\n' + fn(browser, 'string importName(){') + r'''
std::vector<string> shown;
void help(const string& s) { shown.push_back(s); }
void waits_for_restart()  // Import as character while removals wait: the line over the slots
{
''' + line(browser, 'const int f=b.slots.freeAfterRestart();') + line(browser, '(f==1?" slot frees":" slots free")') + r'''}

void say(int family, int n)
{
    for (const string& s : shown) {
        const string drawn = su_help_text(s);
        printf("%d\t%d\t%d\t%s\n", family, n, drawn != s ? 1 : 0, s.c_str());
    }
    shown.clear();
}

int main(int argc, char** argv)
{
    if (argc != 3) return 2;
    std::ifstream in(argv[1], std::ios::binary);
    if (!in) return 2;
    for (string l; std::getline(in, l);)
        g_ui_language.add(l + "\n");
    if (argc != 3 || g_ui_language.labels.size() != std::stoul(argv[2])) return 3;
    UiLanguage limit;
    for (int n=0; n<=16384; ++n) limit.add(std::to_string(n)+"\tlabel");
    if (limit.labels.size()!=16384 || limit.labels.count("16384")) return 4;
    for (int n = 1; n <= 8; ++n) {
        b.slots.used = 8, b.slots.pending = n;  // 8/8, n of them removed: they go at the next start
        help(pendingLine(full()));
        say(1, n);
        waits_for_restart();
        say(2, n);
        if (n < 8) {
            b.slots.used = 7;  // 7/8, n of them removed
            help(pendingLine(full()));
            say(3, n);
        }
    }
    return 0;
}
'''

FAMILY = {1: 'removals waiting at 8/8', 2: 'Import as character: slots free after a restart', 3: 'removals waiting below 8/8'}
bad = 0
with tempfile.TemporaryDirectory() as tmp:
    tmp = pathlib.Path(tmp)
    (tmp / 'counts.cpp').write_text(code, encoding='utf-8')
    subprocess.run(['clang++', '-std=c++20', '-O1', '-g', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    str(tmp / 'counts.cpp'), '-o', str(tmp / 'counts')], check=True)
    for code_of in ('ko-KR', 'zh-CN'):
        pack = root / 'plugins' / f'modmee_language.{code_of}.tsv'
        if code_of in ('ko-KR', 'zh-CN'):
            assert pack.stat().st_size <= 1024 * 1024
            labels = {}
            for line in pack.read_text(encoding='utf-8-sig').splitlines():
                if not line or line.startswith('#'):
                    continue
                key, value = line.split('\t')
                assert key and value.strip() and key not in labels and len(line.encode()) <= 2048, key
                labels[key] = value
            assert len(labels) <= 16384
        if code_of == 'zh-CN':
            for key in ('1 piece', '100 pieces', 'Star this outfit', 'Preview studio'):
                assert labels[key] != key
        out = subprocess.run([str(tmp / 'counts'), str(pack), str(len(labels))], check=True, stdout=subprocess.PIPE, text=True).stdout
        seen = {}
        for row in out.splitlines():
            family, n, translated, text = row.split('\t', 3)
            seen.setdefault(int(family), []).append((int(n), translated == '1', text))
        for family, rows in sorted(seen.items()):
            has = [n for n, t, _ in rows if t]
            if not has:
                print(f'note {code_of}: no line for {FAMILY[family]} ({rows[0][2]!r} and the rest stay English)')
                continue
            for n, t, text in rows:
                if not t:
                    bad += 1
                    print(f'FAIL {code_of}: {FAMILY[family]}, {n}: no line for {text!r} (the pack has the line for {has})')
        # Require all three removal messages in both translated packs.
        for family in (1, 2, 3):
            if not any(t for _, t, _ in seen.get(family, [])):
                bad += 1
                print(f'FAIL {code_of}: no line at all for {FAMILY[family]}')
print(f"{'FAIL' if bad else 'PASS'} the Models page's slot counts in the language packs, one as well")
sys.exit(bool(bad))
