#!/usr/bin/env python3
"""Make a device's web site from the repository: its README (the interface), each build's README, wiring and
AGENTS.md, and the device's site.toml. The pages are plain static files; llms.txt and the raw Markdown are there
for the reader's own AI.

    python3 site/build.py devices/room-multitool OUT [--ref BRANCH] [--head FILE]

--ref   the git ref links to the repository point at (default: the current branch)
--head  a file whose text goes into every page's <head> (for example a site's own statistics script)

The 3D views and the module pages come from craftcore's wiring (CRAFTCORE_PATH, default ~/hardcraft/craftcore):
its viewer, its module registry, and three.js fetched by its viewer/vendor.sh.
"""
import argparse, datetime, html, json, os, re, shutil, subprocess, sys, tomllib
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
GITHUB = "https://github.com/hardcraft-ai/iotcraft"
# the ten jumper colours of Hardcraft wiring, in the order of its standard
RIBBON = ["#d33a2c", "#ef8a17", "#22262b", "#e8c21a", "#2f6fd0", "#2f9e57", "#f4f1ea", "#8a4fc0", "#8e9196", "#8a5a33"]


# ---------- Markdown: the subset the repository's documents use ----------

def inline(t, link):
    out, i = [], 0
    for m in re.finditer(r"`([^`]+)`", t):
        out.append(_inline(t[i:m.start()], link))
        out.append("<code>" + html.escape(m.group(1)) + "</code>")
        i = m.end()
    out.append(_inline(t[i:], link))
    return "".join(out)


def _inline(t, link):
    t = html.escape(t, quote=False)
    t = re.sub(r"!\[([^\]]*)\]\(([^)\s]+)\)",
               lambda m: f'<img src="{html.escape(link(m.group(2)))}" alt="{m.group(1)}" loading="lazy">', t)
    t = re.sub(r"\[([^\]]+)\]\(([^)\s]+)\)", lambda m: f'<a href="{html.escape(link(m.group(2)))}">{m.group(1)}</a>', t)
    t = re.sub(r"\*\*([^*]+)\*\*", r"<strong>\1</strong>", t)
    t = re.sub(r"(?<![\w*])\*([^*\s][^*]*)\*(?![\w*])", r"<em>\1</em>", t)
    return t


def slug(t):
    return re.sub(r"[^a-z0-9]+", "-", re.sub(r"<[^>]+>", "", t).lower()).strip("-")


def markdown(text, link, skip_h1=False):
    """Returns (title, html, headings)."""
    lines, out, heads, title, i = text.splitlines(), [], [], "", 0
    para = []

    def flush():
        if para:
            out.append("<p>" + inline(" ".join(para), link) + "</p>")
            para.clear()

    while i < len(lines):
        ln = lines[i]
        if ln.startswith("```"):
            flush(); lang = ln[3:].strip(); code = []
            i += 1
            while i < len(lines) and not lines[i].startswith("```"):
                code.append(lines[i]); i += 1
            out.append(f'<pre class="koodi" data-lang="{lang}"><button class="kopioi" type="button">Copy</button>'
                       f'<code>{html.escape(chr(10).join(code))}</code></pre>')
        elif m := re.match(r"(#{1,4})\s+(.*)", ln):
            flush(); n, t = len(m.group(1)), m.group(2)
            if n == 1:
                title = t
                if not skip_h1:
                    out.append(f"<h1>{inline(t, link)}</h1>")
            else:
                s = slug(t); heads.append((n, t, s))
                out.append(f'<h{n} id="{s}">{inline(t, link)}</h{n}>')
        elif ln.startswith("|") and i + 1 < len(lines) and re.match(r"^\|[\s:|-]+\|$", lines[i + 1].strip()):
            flush()
            cells = lambda r: [c.strip() for c in r.strip().strip("|").split("|")]
            head = cells(ln); rows = []
            i += 2
            while i < len(lines) and lines[i].startswith("|"):
                rows.append(cells(lines[i])); i += 1
            i -= 1
            t = "<thead><tr>" + "".join(f"<th>{inline(c, link)}</th>" for c in head) + "</tr></thead><tbody>"
            for r in rows:
                t += "<tr>" + "".join(f"<td>{colour_cell(inline(c, link))}</td>" for c in r) + "</tr>"
            out.append(f'<div class="taulu"><table>{t}</tbody></table></div>')
        elif re.match(r"\s*[-*]\s+", ln) or re.match(r"\s*\d+\.\s+", ln):
            flush(); ordered = bool(re.match(r"\s*\d+\.", ln)); items = []
            while i < len(lines) and lines[i].strip():
                if re.match(r"\s*([-*]|\d+\.)\s+", lines[i]):
                    items.append(re.sub(r"^\s*([-*]|\d+\.)\s+", "", lines[i]))
                else:
                    items[-1] += " " + lines[i].strip()
                i += 1
            tag = "ol" if ordered else "ul"
            out.append(f"<{tag}>" + "".join(f"<li>{inline(x, link)}</li>" for x in items) + f"</{tag}>")
            continue
        elif ln.startswith(">"):
            flush(); q = []
            while i < len(lines) and lines[i].startswith(">"):
                q.append(lines[i].lstrip("> ")); i += 1
            out.append("<blockquote>" + inline(" ".join(q), link) + "</blockquote>")
            continue
        elif not ln.strip():
            flush()
        else:
            para.append(ln.strip())
        i += 1
    flush()
    return title, "\n".join(out), heads


WIRE = {"red": 0, "orange": 1, "black": 2, "yellow": 3, "blue": 4, "green": 5, "white": 6, "purple": 7, "grey": 8,
        "brown": 9}


def colour_cell(c):
    """A wire colour in a connection table gets its swatch."""
    m = re.match(r"^(red|orange|black|yellow|blue|green|white|purple|grey|brown)\b(.*)$", c)
    if not m:
        return c
    return f'<span class="lanka" style="--c:{RIBBON[WIRE[m.group(1)]]}"></span>{c}'


# ---------- the site ----------

class Site:
    def __init__(self, device, out, ref, head):
        self.dev = device.resolve()
        self.rel = self.dev.relative_to(REPO).as_posix()
        self.out = out.resolve()
        self.ref = ref
        self.head = head
        self.cfg = tomllib.loads((self.dev / "site.toml").read_text())
        self.host = self.cfg["host"]
        self.today = datetime.date.today().isoformat()
        self.builds = sorted(p.name for p in (self.dev / "builds").iterdir() if (p / "README.md").exists())
        self.craftcore = Path(os.environ.get("CRAFTCORE_PATH", Path.home() / "hardcraft/craftcore"))
        self.viewer = self.craftcore / "wiring/viewer"
        self.has3d = (self.viewer / "wiring3d.js").exists()
        self.cc_ref = subprocess.run(["git", "-C", str(self.craftcore), "rev-parse", "--abbrev-ref", "HEAD"],
                                     capture_output=True, text=True).stdout.strip() or "main"
        self.modules = {}                  # module id -> (module, [(build, label)])
        if self.has3d:
            sys.path.insert(0, str(self.craftcore / "wiring"))
        self.pages = []                    # (url, title) for the sitemap
        self.mdfiles = []                  # (url, title, repo path) for llms.txt

    # where a document of the repository lives on the site
    def page_of(self, repo_path):
        p = repo_path.rstrip("/")
        if p in (self.rel, f"{self.rel}/README.md"):
            return "/interface/"
        for b in self.builds:
            base = f"{self.rel}/builds/{b}"
            if p in (base, f"{base}/README.md"):
                return f"/builds/{b}/"
            if p == f"{base}/AGENTS.md":
                return f"/builds/{b}/ai/"
            if p == f"{base}/wiring.md":
                return f"/builds/{b}/wiring/"
        return None

    def linker(self, doc_dir, assets):
        """Makes the link function for a document in doc_dir (repo-relative); assets collects files to copy."""
        def link(target):
            if re.match(r"^[a-z]+:", target) or target.startswith("#"):
                return target
            path, _, frag = target.partition("#")
            p = os.path.normpath(os.path.join(doc_dir, path)) if path else doc_dir
            page = self.page_of(p)
            if page:
                return page + ("#" + frag if frag else "")
            if p.endswith(".svg") and (REPO / p).exists():
                assets.append(p)
                return "/files/" + p.split("/builds/", 1)[-1] if "/builds/" in p else "/files/" + Path(p).name
            kind = "tree" if (REPO / p).is_dir() else "blob"
            return f"{GITHUB}/{kind}/{self.ref}/{p}" + ("#" + frag if frag else "")
        return link

    def copy_asset(self, p):
        dst = self.out / "files" / (p.split("/builds/", 1)[-1] if "/builds/" in p else Path(p).name)
        dst.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(REPO / p, dst)
        return dst

    # ----- page frame -----
    def frame(self, url, title, body, desc=None, wide=False):
        c = self.cfg
        nav = [("/", c["name"]), ("/interface/", "Interface")] + \
              [(f"/builds/{b}/", b) for b in self.builds] + \
              ([("/modules/", "Modules")] if self.modules else []) + [("/ai/", "With your AI")]
        navh = "".join(f'<a href="{u}"{" aria-current=page" if u == url else ""}>{html.escape(t)}</a>' for u, t in nav)
        ribbon = "".join(f'<i style="background:{x}"></i>' for x in RIBBON)
        d = html.escape(desc or c["tagline"])
        full = f"{c['name']} · IoTCraft" if url == "/" else f"{title} · {c['name']}"
        page = f"""<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>{html.escape(full)}</title>
<meta name="description" content="{d}">
<meta name="color-scheme" content="light dark">
<meta property="og:title" content="{html.escape(full)}">
<meta property="og:description" content="{d}">
<meta property="og:url" content="https://{self.host}{url}">
<link rel="canonical" href="https://{self.host}{url}">
<link rel="alternate" type="text/plain" title="For AI assistants" href="/llms.txt">
<link rel="icon" href="/favicon.svg">
<link rel="stylesheet" href="/site.css">
{self.head3d() if "data-scene=" in body else ""}{self.head}</head>
<body>
<div class="nauha" aria-hidden="true">{ribbon}</div>
<header class="yla"><span class="ylavasen"><a class="emo" href="https://hardcraft.ai" title="Hardcraft: all the Crafts" aria-label="Hardcraft home" data-umami-event="nav-hardcraft"><svg viewBox="0 0 32 32" width="30" height="30" aria-hidden="true"><rect width="32" height="32" rx="7" fill="#111"/><circle cx="16" cy="16" r="5" fill="#37c47a"/></svg><span>Hardcraft</span></a><span class="erotin" aria-hidden="true">/</span><a class="merkki" href="/">IoTCraft · {html.escape(c['name'])}</a></span>
<nav>{navh}</nav></header>
<main class="{'leveä' if wide else ''}">
{body}
</main>
<footer>
<p>Part of <a href="https://hardcraft.ai">Hardcraft</a>: open hardware, designed with AI. Source:
<a href="{GITHUB}">github.com/hardcraft-ai/iotcraft</a>. Code Apache-2.0, documents and drawings CC BY 4.0, hardware
CERN-OHL-S-2.0. Made from the repository on {self.today}.</p>
</footer>
<script src="/site.js" defer></script>
</body>
</html>
"""
        dst = self.out / url.lstrip("/") / "index.html"
        dst.parent.mkdir(parents=True, exist_ok=True)
        dst.write_text(page)
        self.pages.append((url, title))

    # ----- 3D -----
    def head3d(self):
        return ('<link rel="stylesheet" href="/3d/wiring3d.css">\n<script type="importmap">{"imports": {'
                '"three": "/3d/vendor/three.module.min.js", '
                '"three/addons/controls/OrbitControls.js": "/3d/vendor/OrbitControls.js"}}</script>\n'
                '<script type="module">import { mount } from "/3d/wiring3d.js";\n'
                'const go = (el) => mount(el, el.dataset.scene, { labels: el.dataset.labels !== "off", legend: el.dataset.legend !== "off" });\n'
                'for (const el of document.querySelectorAll("[data-scene]")) {\n'
                '  if (el.getBoundingClientRect().top < innerHeight + 200) { go(el); continue; }\n'
                '  new IntersectionObserver((e, o) => { if (e[0].isIntersecting) { o.disconnect(); go(el); } },\n'
                '                           { rootMargin: "200px" }).observe(el);\n'
                '}</script>\n')

    def view3d(self, scene, height, fallback="", labels=True, cls="", legend=True):
        if not self.has3d:
            return fallback
        return (f'<div class="w3d-paikka {cls}" style="height:{height}" data-scene="{scene}"'
                f'{"" if labels else " data-labels=off"}{"" if legend else " data-legend=off"} role="img" aria-label="3D view: drag to turn, scroll or pinch to zoom">'
                f'</div><noscript>{fallback}</noscript>')

    def doc_page(self, url, repo_path, lead=None, extra="", aside="", top=""):
        assets = []
        text = (REPO / repo_path).read_text()
        title, body, heads = markdown(text, self.linker(str(Path(repo_path).parent), assets), skip_h1=True)
        for a in assets:
            self.copy_asset(a)
        toc = "".join(f'<a href="#{s}" class="t{n}">{html.escape(re.sub(r"[`*]", "", t))}</a>'
                      for n, t, s in heads if n <= 3)
        src = f"{GITHUB}/blob/{self.ref}/{repo_path}"
        md = "/md/" + repo_path
        page = f"""<div class="dokotsikko">{lead or ''}<h1>{inline(title, lambda x: x)}</h1>
<p class="lahde"><a href="{src}">Source on GitHub</a> · <a href="{md}">Markdown, for your AI</a></p></div>
{top}<div class="doku"><aside class="sisalto">{aside}<nav>{toc}</nav></aside><article>{body}{extra}</article></div>"""
        self.frame(url, re.sub(r"[`*]", "", title), page)
        self.raw_md(repo_path, title)

    def raw_md(self, repo_path, title):
        """The document as Markdown, its relative links made absolute, for an AI to read."""
        text = (REPO / repo_path).read_text()
        base = str(Path(repo_path).parent)

        def fix(m):
            t = m.group(2)
            if re.match(r"^[a-z]+:", t) or t.startswith("#"):
                return m.group(0)
            p = os.path.normpath(os.path.join(base, t.split("#")[0]))
            if p.endswith(".md") or self.page_of(p):
                target = f"https://{self.host}/md/{p if p.endswith('.md') else p + '/README.md'}"
                if not (REPO / target.split('/md/', 1)[1]).exists():
                    target = f"{GITHUB}/tree/{self.ref}/{p}"
            else:
                target = f"{GITHUB}/{'tree' if (REPO / p).is_dir() else 'blob'}/{self.ref}/{p}"
            return f"{m.group(1)}({target})"
        text = re.sub(r"(!?\[[^\]]*\])\(([^)\s]+)\)", fix, text)
        dst = self.out / "md" / repo_path
        dst.parent.mkdir(parents=True, exist_ok=True)
        dst.write_text(text)
        self.mdfiles.append((f"/md/{repo_path}", re.sub(r"[`*]", "", title), repo_path))

    # ----- the pages -----
    def home(self):
        c = self.cfg
        cards = "".join(f'<article class="kortti"><span class="kentta">{html.escape(m["field"])}</span>'
                        f'<h3>{html.escape(m["title"])}</h3><p>{html.escape(m["text"])}</p></article>'
                        for m in c["measure"])
        steps = "".join(f'<li><h3>{html.escape(s["title"])}</h3><p>{html.escape(s["text"])}</p></li>' for s in c["step"])
        builds = ""
        for b in self.builds:
            t = (self.dev / "builds" / b / "README.md").read_text().splitlines()[0].lstrip("# ")
            t = t.split("·", 1)[-1].strip()
            fig = ""
            if (self.dev / "builds" / b / "wiring.svg").exists():
                fig = f'<img src="/files/{b}/wiring.svg" alt="Wiring of {b}" loading="lazy">'
            builds += (f'<a class="build" href="/builds/{b}/">{fig}<span><b class="mono">{b}</b>'
                       f'<span>{html.escape(t)}</span></span></a>')
            self.copy_asset(f"{self.rel}/builds/{b}/wiring.svg")
        sample = re.search(r"```json\n(.*?)```", (self.dev / "README.md").read_text(), re.S)
        sample = html.escape(sample.group(1).strip()) if sample else ""
        prompt = self.prompt()
        b0 = self.builds[0]
        body = f"""<section class="sankari"><div>
<p class="tila">{html.escape(c['status'])}</p>
<h1>{html.escape(c['tagline'])}</h1>
<p class="ingressi">{html.escape(c['lead'])}</p>
<p class="linkit"><a class="nappi" href="/builds/{self.builds[0]}/" data-umami-event="hero-build">Build one</a>
<a class="nappi toinen" href="/ai/" data-umami-event="hero-ai">Build it with your AI</a>
<a class="toissijainen" href="{GITHUB}" data-umami-event="hero-github">GitHub →</a></p>
</div>{self.view3d(f"/files/{b0}/wiring.scene.json", "min(70vh, 560px)",
  f'<a class="sankarikuva" href="/builds/{b0}/"><img src="/files/{b0}/wiring.svg" alt="Wiring drawing of the {b0} build"></a>', cls="sankari3d", legend=False)}
</section>

<section><div class="nro">01 / WHAT IT KNOWS</div><h2>Six senses, one JSON line.</h2>
<div class="rivisto">{cards}</div>
<pre class="koodi json"><button class="kopioi" type="button">Copy</button><code>{sample}</code></pre>
<p class="huom">Ask <code>++read</code> over USB, Wi-Fi or Bluetooth and this comes back. A field that a build has no
sensor for is left out; a field never changes its name, unit or meaning. <a href="/interface/">The whole interface →</a></p>
</section>

<section><div class="nro">02 / ONE DEVICE, MANY BUILDS</div><h2>Make it from what you have.</h2>
<p class="ingressi">A <b>build</b> is one way of making the device: modules on jumper wires to some controller, or a
board for some processor. Every build answers the same way, so whatever talks to it never needs to know which one it is.</p>
<div class="buildit">{builds}<div class="build tuleva"><span><b class="mono">pico-w-board</b><span>The same on a
circuit board. Planned.</span></span></div><div class="build tuleva"><span><b class="mono">your build</b><span>Another
controller, your own modules: your AI writes the wiring file, the tool draws it.</span></span></div></div>
</section>

<section><div class="nro">03 / FROM BOX OF PARTS TO READINGS</div><h2>Four steps.</h2>
<ol class="polku">{steps}</ol></section>

<section id="ai"><div class="nro">04 / WITH YOUR AI</div><h2>Your AI reads the same documents you do.</h2>
<p class="ingressi">Every page here is also plain Markdown, and <a href="/llms.txt">llms.txt</a> lists them. Each build
carries notes written for the AI that works on it: where things are, what was decided and why, what to check before
trusting the hardware. Paste this to your assistant to start:</p>
<pre class="koodi kehote"><button class="kopioi" type="button" data-umami-event="prompt-copy">Copy</button><code>{html.escape(prompt)}</code></pre>
<p class="huom"><a href="/ai/">What it can do with you →</a></p>
</section>"""
        self.frame("/", c["name"], body)

    def prompt(self):
        return (f"Read https://{self.host}/llms.txt and the documents it lists. I want to build the IoTCraft "
                f"{self.cfg['name'].lower()}. Here is what I have: <controller, modules, tools>. Help me pick a build "
                f"(or make a new one), wire it with me one module at a time, flash it, and connect its readings to "
                f"<my home automation>. Check every module's pin order against the one in my hand before I plug it in.")

    def ai_page(self):
        agents = "".join(f'<li><a href="/builds/{b}/ai/"><b class="mono">{b}</b></a>: notes for an AI working on this build</li>'
                         for b in self.builds if (self.dev / "builds" / b / "AGENTS.md").exists())
        body = f"""<div class="dokotsikko"><div class="nro">WITH YOUR AI</div><h1>Built with an AI at your side.</h1>
<p class="ingressi">IoTCraft has no chatbot of its own. Your assistant (in a terminal, an editor or a browser) reads these
documents, the code and the wiring files, and works with you on your bench, with your parts and your home's system.</p></div>
<article class="proosa">
<h2>Start here</h2>
<pre class="koodi kehote"><button class="kopioi" type="button" data-umami-event="prompt-copy">Copy</button><code>{html.escape(self.prompt())}</code></pre>
<h2>What it reads</h2>
<ul>
<li><a href="/llms.txt">llms.txt</a>: the map of this site for an AI, <a href="/llms-full.txt">llms-full.txt</a> everything in one file.</li>
<li><a href="/md/{self.rel}/README.md">The interface</a>: commands, the JSON reading, what every build must keep.</li>
{agents}
<li>The repository: <a href="{GITHUB}">{GITHUB.split('://')[1]}</a>.</li>
</ul>
<h2>What it can do with you</h2>
<ul>
<li><b>Choose and wire a build.</b> It reads the wiring table and walks you through it module by module, in the colours of
the drawing, and asks you to read the print on each module before you plug it in.</li>
<li><b>Make a new build.</b> Another controller or other modules: it writes a <code>wiring.toml</code>, and
<a href="https://github.com/hardcraft-ai/craftcore/tree/main/wiring">Hardcraft wiring</a> draws it, checks voltages, pins
and addresses, and writes the firmware's pin header and a KiCad schematic.</li>
<li><b>Build and flash.</b> It runs the build, names the port it flashes (never the first one it finds) and reads the
first <code>++scan</code> back to you.</li>
<li><b>Connect your home.</b> Readings are one JSON line on a text link: it writes the bridge to your home automation,
learns your heat pump's remote into infrared slots, and keeps them.</li>
<li><b>Find faults.</b> A sensor that stops answering is power-cycled by the firmware and counted; it reads the counters
and the wiring checks with you.</li>
</ul>
<h2>Rules it keeps</h2>
<ul>
<li>A pin is chosen in <code>wiring.toml</code> only; drawings, tables and the firmware's pins are made from it.</li>
<li>The interface does not change between builds: a new field may be added, an old one keeps its name, unit and meaning.</li>
<li>The easiest wiring wins, even if it costs pins: one wire from one pin to one pin, no shared bus.</li>
</ul>
</article>"""
        self.frame("/ai/", "With your AI", body)

    def build_pages(self):
        for b in self.builds:
            base = f"{self.rel}/builds/{b}"
            aside = ""
            if (REPO / base / "wiring.svg").exists():
                aside = (f'<p class="pienet"><a href="/files/{b}/wiring.svg">Wiring drawing (SVG)</a>'
                         f'<br><a href="/builds/{b}/wiring/">Connections, wire by wire</a>')
                sch = next((REPO / base / "schematic").glob("*.svg"), None) if (REPO / base / "schematic").exists() else None
                if sch:
                    rel = sch.relative_to(REPO).as_posix()
                    self.copy_asset(rel)
                    aside += f'<br><a href="/files/{rel.split("/builds/", 1)[1]}">Schematic (SVG)</a>'
                aside += f'<br><a href="/builds/{b}/ai/">Notes for your AI</a></p>'
            top = ""
            if (REPO / base / "wiring.scene.json").exists():
                self.copy_asset(f"{base}/wiring.scene.json")
                top = (self.view3d(f"/files/{b}/wiring.scene.json", "min(72vh, 640px)", cls="leveä3d") +
                       '<p class="kuvateksti">The wiring in 3D, made from the same wiring.toml as the drawing below: drag to '
                       'turn, scroll or pinch to zoom, point at a wire for its net, click a board for the module.</p>')
            self.doc_page(f"/builds/{b}/", f"{base}/README.md", lead='<div class="nro">BUILD</div>', aside=aside, top=top)
            if (REPO / base / "wiring.md").exists():
                self.doc_page(f"/builds/{b}/wiring/", f"{base}/wiring.md", lead=f'<div class="nro">BUILD · {b}</div>')
            if (REPO / base / "AGENTS.md").exists():
                self.doc_page(f"/builds/{b}/ai/", f"{base}/AGENTS.md", lead=f'<div class="nro">BUILD · {b} · FOR YOUR AI</div>')

    # ----- the module registry: every module a build uses, from craftcore's wiring/modules -----
    def collect_modules(self):
        if not self.has3d:
            return
        import wiring
        dirs = [str(self.craftcore / "wiring/modules")]
        for b in self.builds:
            wt = self.dev / "builds" / b / "wiring.toml"
            if not wt.exists():
                continue
            build = tomllib.loads(wt.read_text())
            for pid, p in build.get("part", {}).items():
                m = wiring.load_module(p["module"], [str(wt.parent / "modules")] + dirs)
                self.modules.setdefault(m["id"], [m, []])[1].append((b, p.get("label", m["name"])))

    def module_pages(self):
        if not self.modules:
            return
        import wiring, wiring3d
        kinds = {"supply": "supply in", "ground": "ground", "clock": "clock", "data": "data", "in": "input", "out": "output",
                 "select": "select", "io": "in/out", "special": "special", "supply-out": "supply out"}
        checked = {"maker": "from the maker's documentation", "module": "checked on a module in hand",
                   "no": "not checked against a module yet"}
        cards = ""
        for mid, (m, uses) in sorted(self.modules.items(), key=lambda x: (not x[1][0].get("controller"), x[0])):
            out = self.out / "modules" / mid
            out.mkdir(parents=True, exist_ok=True)
            (out / "module.scene.json").write_text(json.dumps(wiring3d.module_scene(m), indent=1))
            src = Path(m["_file"])
            md = [f"# {m['name']}", "", f"{m.get('what', '')}. Maker: {m.get('maker', '')} {m.get('part', '')}".rstrip(), ""]
            rows = [("Maker", f"{m.get('maker', '')} {m.get('part', '')}".strip()), ("What", m.get("what", "")),
                    ("Supply", f"{m['supply'][0]} – {m['supply'][1]} V" if m.get("supply") else ""),
                    ("Logic", f"{m['io']} V" if isinstance(m.get("io"), (int, float)) else "same as the supply" if m.get("io") else ""),
                    ("Current", f"{m['supply_ma']} mA" if m.get("supply_ma") else ""),
                    ("I²C", ", ".join(m.get("i2c", []))),
                    ("Size", " × ".join(f"{v:g}" for v in (m.get("board", {}).get("size") or m.get("size", []))) + " mm"),
                    ("Pin order", checked.get(m.get("verified", "no"), m.get("verified", "")) +
                     (f": {m['verified_note']}" if m.get("verified_note") else ""))]
            facts = "".join(f"<tr><th>{k}</th><td>{html.escape(str(v))}</td></tr>" for k, v in rows if v)
            md += [f"- {k}: {v}" for k, v in rows if v] + [""]
            pins = ""
            for c in m.get("connector", []) + m.get("other_connector", []):
                trs = ""
                md += [f"## Connector {c.get('name', '')} ({c.get('type', 'header')})", "", "| Pin | Name | Kind |", "|---|---|---|"]
                for i, q in enumerate(c["pins"]):
                    q = q if isinstance(q, dict) else {"n": i + 1, "name": q}
                    wire = f'<span class="lanka" style="--c:{RIBBON[WIRE[q["wire"]]]}"></span>{q["wire"]}' if q.get("wire") in WIRE else ""
                    trs += (f'<tr><td class="mono">{q["n"]}</td><td class="mono"><b>{html.escape(q["name"])}</b></td>'
                            f'<td>{kinds.get(q.get("kind", ""), q.get("kind", ""))}</td><td>{wire}</td></tr>')
                    md.append(f"| {q['n']} | {q['name']} | {q.get('kind', '')} |")
                md.append("")
                pins += (f'<h3>{html.escape(c.get("name", ""))} · {c.get("type", "header")}'
                         f'{" · not used by these builds" if c in m.get("other_connector", []) else ""}</h3>'
                         f'<div class="taulu"><table><thead><tr><th>Pin</th><th>Name</th><th>Kind</th><th>Cable</th></tr></thead>'
                         f'<tbody>{trs}</tbody></table></div>')
            circ = m.get("circuit", {})
            circuit = ""
            if circ:
                parts = "".join(f'<tr><td class="mono">{html.escape(x.get("ref", ""))}</td><td>{html.escape(x.get("part", "") or x.get("value", ""))}</td>'
                                f'<td>{html.escape(x.get("what", ""))}</td></tr>' for x in circ.get("parts", []))
                nets = "".join(f'<tr><td class="mono"><b>{html.escape(n["net"])}</b></td><td class="mono">{html.escape(" ".join(n.get("pins", [])))}</td>'
                               f'<td>{html.escape(n.get("note", ""))}</td></tr>' for n in circ.get("nets", []) if isinstance(n, dict))
                notes = "".join(f"<li>{html.escape(x)}</li>" for x in circ.get("notes", []))
                conf = m.get("sources", {}).get("confidence", {})
                circuit = (f'<h2 id="circuit">Circuit</h2><p class="huom">As facts, in our own drawing: '
                           f'{html.escape(conf.get("circuit", "") or conf.get("pinout", ""))}. The schematic sheet below is drawn from these lines.</p>'
                           f'<div class="taulu"><table><thead><tr><th>Ref</th><th>Part / value</th><th>What</th></tr></thead><tbody>{parts}</tbody></table></div>'
                           + (f'<div class="taulu"><table><thead><tr><th>Net</th><th>Pins</th><th></th></tr></thead><tbody>{nets}</tbody></table></div>' if nets else "")
                           + (f"<ul>{notes}</ul>" if notes else ""))
                md += ["## Circuit", "", "| Ref | Part / value | What |", "|---|---|---|"]
                md += [f"| {x.get('ref', '')} | {x.get('part', '') or x.get('value', '')} | {x.get('what', '')} |" for x in circ.get("parts", [])]
                md += ["", "| Net | Pins |", "|---|---|"]
                md += [f"| {n['net']} | {' '.join(n.get('pins', []))} |" for n in circ.get("nets", []) if isinstance(n, dict)]
                md += [""] + [f"- {x}" for x in circ.get("notes", [])] + [""]
            sheet = ""
            sdir = self.craftcore / "sheets" / mid
            if (sdir / "sheet.toml").exists() and (sdir / f"{mid}.svg").exists():
                st = tomllib.loads((sdir / "sheet.toml").read_text())
                shutil.copy(sdir / f"{mid}.svg", out / f"{mid}.svg")
                shutil.copy(sdir / f"{mid}.kicad_sch", out / f"{mid}.kicad_sch")
                ports = ", ".join(f'<code>{html.escape(x["name"])}</code>' for x in st.get("ports", []))
                miss = "".join(f"<li>{html.escape(x)}</li>" for x in st.get("missing", []))
                arch = f"https://github.com/hardcraft-ai/craftcore/tree/{self.cc_ref}/sheets/{mid}"
                status = {"drawn": "drawn from the module's circuit, not yet built on a board of ours",
                          "built": "built on a board of ours", "tested": "on a board of ours that passed its tests"}.get(st.get("status"), st.get("status", ""))
                sheet = (f'<h2 id="sheet">Schematic sheet</h2>'
                         f'<p>The same circuit as a KiCad sheet, to drop into a board of your own as a hierarchical sheet. '
                         f'Ports: {ports}; ground is <code>GND</code>. Version {html.escape(st.get("version", ""))}, {html.escape(status)}.'
                         + (f' {html.escape(st["note"])}' if st.get("note") else "") + '</p>'
                         f'<figure class="arkki"><a href="/modules/{mid}/{mid}.svg"><img src="/modules/{mid}/{mid}.svg" alt="Schematic sheet of {html.escape(m["name"])}" loading="lazy"></a></figure>'
                         f'<p><a href="/modules/{mid}/{mid}.kicad_sch" download>{mid}.kicad_sch</a> (KiCad 10) · '
                         f'<a href="{arch}">in the sheet archive</a>, with its sheet.toml</p>'
                         + (f'<p class="huom">Still missing:</p><ul>{miss}</ul>' if miss else "")
                         + f'<pre><code>pcbcraft schematic sheet BOARD.kicad_sch --add {mid}.kicad_sch \\\n    --nets '
                         + ",".join(f'{x["name"]}=NET' for x in st.get("ports", [])) + '</code></pre>')
                md += ["## Schematic sheet", "", f"KiCad sheet: https://{self.cfg['host']}/modules/{mid}/{mid}.kicad_sch "
                       f"(version {st.get('version', '')}, {st.get('status', '')}). Ports: " + ", ".join(x["name"] for x in st.get("ports", [])) + ". Ground: GND.",
                       "", f"Take it into a board: `pcbcraft schematic sheet BOARD.kicad_sch --add {mid}.kicad_sch --nets PORT=NET,...`", ""]
                md += [f"- missing: {x}" for x in st.get("missing", [])] + [""]
            srcs = m.get("sources", {})
            links = "".join(f'<li><a href="{html.escape(u)}">{html.escape(u.split("://", 1)[-1])}</a></li>' for u in srcs.get("urls", []))
            conf = "".join(f"<li>{html.escape(k)}: {html.escape(v)}</li>" for k, v in srcs.get("confidence", {}).items())
            md += ["## Sources", ""] + [f"- {u}" for u in srcs.get("urls", [])] + [""]
            usedin = ", ".join(f'<a href="/builds/{b}/">{b}</a> as {html.escape(l)}' for b, l in uses)
            repo_file = f"https://github.com/hardcraft-ai/craftcore/blob/{self.cc_ref}/wiring/modules/{mid}/module.toml"
            body = f"""<div class="dokotsikko"><div class="nro">MODULE</div><h1>{html.escape(m['name'])}</h1>
<p class="lahde">{html.escape(m.get('what', ''))} · used in {usedin} · <a href="{repo_file}">module.toml</a> ·
<a href="/md/modules/{mid}.md">Markdown, for your AI</a></p></div>
<div class="moduuli">
{self.view3d(f"/modules/{mid}/module.scene.json", "420px", labels=False)}
<div><div class="taulu"><table><tbody>{facts}</tbody></table></div>
<p class="huom">The 3D shape is drawn from the module's numbers: {html.escape(srcs.get("confidence", {}).get("dimensions", "an outline and a header row") if srcs else "an outline and a header row, estimated")}.
No photo yet: photos here are our own, taken when the module is on the bench.</p></div>
</div>
<article class="proosa">
<h2 id="pins">Pins</h2>{pins}
{circuit}
{sheet}
<h2 id="sources">Sources</h2><ul>{links}</ul>{f"<p class='huom'>How sure:</p><ul>{conf}</ul>" if conf else ""}
</article>"""
            self.frame(f"/modules/{mid}/", m["name"], body, desc=f"{m['name']}: {m.get('what', '')}. Pins, circuit and 3D shape.")
            (self.out / "md" / "modules").mkdir(parents=True, exist_ok=True)
            (self.out / "md" / "modules" / f"{mid}.md").write_text("\n".join(md) + "\n")
            self.mdfiles.append((f"/md/modules/{mid}.md", f"Module: {m['name']}", f"modules/{mid}"))
            mark = {"no": '<span class="merkinta varo">check pins</span>'}.get(m.get("verified", "no"), "")
            cards += (f'<a class="kortti moduulikortti" href="/modules/{mid}/"><span class="kentta">{html.escape(m.get("maker", ""))} '
                      f'{html.escape(m.get("part", ""))}</span><h3>{html.escape(m["name"])}</h3><p>{html.escape(m.get("what", ""))}</p>{mark}</a>')
        body = f"""<div class="dokotsikko"><div class="nro">MODULES</div><h1>The parts the builds are made of.</h1>
<p class="ingressi">Every module a build of this device uses, with its pins in order, its circuit as facts, where each
number came from and how sure it is. The same registry draws the wiring, checks it, and gives each module's circuit as
a KiCad schematic sheet, to drop into a board of your own when a build becomes a board.</p></div>
<div class="rivisto" style="margin-top:2rem">{cards}</div>"""
        self.frame("/modules/", "Modules", body)

    def llms(self):
        c = self.cfg
        lines = [f"# IoTCraft {c['name']}", "", f"> {c['tagline']} {c['lead']}", "",
                 "This site is made from the open repository " + GITHUB + f" (ref {self.ref}). Every page is also "
                 "plain Markdown under /md/; links in it are absolute. A device's README is its interface, which "
                 "every build keeps; each build's AGENTS.md holds notes for the AI that works on it.", "",
                 "## Documents", ""]
        for url, title, _ in self.mdfiles:
            lines.append(f"- [{title}](https://{self.host}{url})")
        lines += ["", "## Optional", "",
                  f"- [Repository]({GITHUB}): code, libraries, wiring files, schematics",
                  "- [Hardcraft wiring](https://github.com/hardcraft-ai/craftcore/tree/main/wiring): how module wiring is "
                  "described, drawn and checked",
                  "- [craftcore](https://github.com/hardcraft-ai/craftcore): the line protocol over USB, Wi-Fi and Bluetooth"]
        (self.out / "llms.txt").write_text("\n".join(lines) + "\n")
        full = [f"# IoTCraft {c['name']}: all documents\n"]
        for url, title, _ in self.mdfiles:
            full.append(f"\n\n---\n<!-- https://{self.host}{url} -->\n\n" + (self.out / url.lstrip("/")).read_text())
        (self.out / "llms-full.txt").write_text("".join(full))

    def statics(self):
        here = Path(__file__).parent
        for f in ("site.css", "site.js", "favicon.svg"):
            shutil.copyfile(here / f, self.out / f)
        if self.has3d:
            d = self.out / "3d"
            d.mkdir(exist_ok=True)
            for f in ("wiring3d.js", "wiring3d.css"):
                shutil.copyfile(self.viewer / f, d / f)
            subprocess.run(["sh", str(self.viewer / "vendor.sh"), str(d / "vendor")], check=True)
        (self.out / "robots.txt").write_text(f"User-agent: *\nAllow: /\nDisallow: /u/\n\nSitemap: https://{self.host}/sitemap.xml\n")
        urls = "".join(f"  <url><loc>https://{self.host}{u}</loc><lastmod>{self.today}</lastmod></url>\n" for u, _ in self.pages)
        (self.out / "sitemap.xml").write_text('<?xml version="1.0" encoding="UTF-8"?>\n'
                                              '<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">\n' + urls + "</urlset>\n")

    def make(self):
        if self.out.exists():
            shutil.rmtree(self.out)
        self.out.mkdir(parents=True)
        self.collect_modules()
        self.doc_page("/interface/", f"{self.rel}/README.md", lead='<div class="nro">THE DEVICE</div>')
        self.build_pages()
        self.home()
        self.ai_page()
        self.module_pages()
        self.llms()
        self.statics()
        print(f"{self.out}: {len(self.pages)} pages, {len(self.mdfiles)} Markdown documents for AI, ref {self.ref}")


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("device"); a.add_argument("out")
    a.add_argument("--ref"); a.add_argument("--head")
    o = a.parse_args()
    ref = o.ref or subprocess.run(["git", "-C", str(REPO), "rev-parse", "--abbrev-ref", "HEAD"],
                                  capture_output=True, text=True).stdout.strip() or "main"
    head = Path(o.head).read_text() if o.head else ""
    Site(Path(o.device), Path(o.out), ref, head).make()


if __name__ == "__main__":
    sys.exit(main())
