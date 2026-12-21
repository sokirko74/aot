"""The comparison of AOT seman and Natasha with SynTagRus (UD): unlabeled relations between content words, undirected
(the direction of a semantic relation is often not syntactic). The conventions of seman are converted to UD:
a coordination node (MUA) -> the first member heads the others, a copula node (Copul) -> the copula verb, an analytical
form ("БЫЛИ-НАМЕЧЕНЫ") covers both words, the lexical functions (Oper1 РОЛЬ -> ИГРАЮТ) are relations."""
import json, difflib
CONTENT = {"NOUN", "PROPN", "VERB", "ADJ", "ADV", "NUM", "PRON", "DET", "INTJ"}

def read_gold(path):
    sents, cur = [], []
    for line in open(path, encoding="utf-8"):
        line = line.rstrip("\n")
        if not line:
            if cur: sents.append(cur); cur = []
            continue
        if line.startswith("#"): continue
        c = line.split("\t")
        if "-" in c[0] or "." in c[0]: continue
        cur.append((c[1], c[3], int(c[6]) - 1))   # form, upos, head (-1 = root)
    if cur: sents.append(cur)
    return sents

def align(sys_tokens, gold_tokens):
    a = [t.lower().replace("ё", "е") for t in sys_tokens]
    b = [t.lower().replace("ё", "е") for t in gold_tokens]
    m = {}
    for blk in difflib.SequenceMatcher(None, a, b, autojunk=False).get_matching_blocks():
        for k in range(blk.size): m[blk.a + k] = blk.b + k
    # several system tokens for one gold token: "1", ",", "3" of AOT for "1,3" of SynTagRus
    used = set(m.values())
    for i in range(len(a)):
        if i in m: continue
        for j in range(len(b)):
            if j in used or not b[j].startswith(a[i]): continue
            k, cat = i, ""
            while k < len(a) and k not in m and len(cat) < len(b[j]):
                cat += a[k]; k += 1
            if cat == b[j] and k - i > 1:
                for x in range(i, k): m[x] = j
                used.add(j)
                break
    return m

def align_spans(sys_tokens, gold_tokens, m):
    # one system token for several gold tokens: "ИТ-предприятий" of AOT and Natasha for "ИТ", "-", "предприятий" of
    # SynTagRus; returns {system token: [gold tokens]}, the token is aligned to the first gold token
    a = [t.lower().replace("ё", "е") for t in sys_tokens]
    b = [t.lower().replace("ё", "е") for t in gold_tokens]
    used, spans = set(m.values()), {}
    for i in range(len(a)):
        if i in m: continue
        for j in range(len(b)):
            if j in used or not a[i].startswith(b[j]): continue
            k, cat = j, ""
            while k < len(b) and k not in used and len(cat) < len(a[i]):
                cat += b[k]; k += 1
            if cat == a[i] and k - j > 1:
                spans[i] = list(range(j, k))
                m[i] = j
                used |= set(spans[i])
                break
    return spans

def token_sets(nos, m, spans):
    out = set()
    for x in nos:
        out |= set(spans.get(x, [m[x]] if x in m else []))
    return out

def gold_edges(g):
    e = set()
    for d, (_, pos, h) in enumerate(g):
        if h >= 0 and pos in CONTENT and g[h][1] in CONTENT: e.add((h, d))
    return e

def score(pairs_per_sent, golds):
    # pairs: list of (head_set, dep_set, merged_sets) per sentence
    tp_u = tp_d = n_sys = 0; cov = n_gold = 0
    for (rels, merged), g in zip(pairs_per_sent, golds):
        ge = gold_edges(g); gu = {frozenset(x) for x in ge}
        content = {i for i, t in enumerate(g) if t[1] in CONTENT}
        for hs, ds in rels:
            hs, ds = hs & content, ds & content
            if not hs or not ds: continue
            n_sys += 1
            if any(frozenset((h, d)) in gu for h in hs for d in ds): tp_u += 1
            if any((h, d) in ge for h in hs for d in ds): tp_d += 1
        for h, d in ge:
            n_gold += 1
            if any((h in hs and d in ds) or (d in hs and h in ds) for hs, ds in rels) or \
               any(h in m and d in m for m in merged): cov += 1
    p, r = tp_u / n_sys, cov / n_gold
    return {"relations": n_sys, "gold": n_gold, "P": p, "R": r, "F1": 2 * p * r / (p + r), "directed_P": tp_d / n_sys}

def node_token_set(nd, syn_words, m, spans):
    # an analytical form is one word of seman ("БЫЛИ-НАМЕЧЕНЫ") with the number of the first syntax word
    out = set()
    for w in nd["words"]:
        no = w["syn_word_no"]
        parts = w["word"].split("-")
        nos = [no]
        if len(parts) > 1 and 0 <= no < len(syn_words) and syn_words[no].upper() != w["word"]:
            k = no + 1
            while k < len(syn_words) and len(nos) < len(parts):
                if syn_words[k].upper() == parts[len(nos)]:
                    nos.append(k)
                k += 1
        out |= token_sets(nos, m, spans)
    return out

def convert_mua(r, node_tokens):
    # a coordination node of seman ("MUA: И" -> its members) to UD: the first member is the head of the other members
    # and takes the relations of the coordination node
    rels = [(x["source_node"], x["target_node"]) for x in r["relations"] + r.get("lex_functs", [])
            if x["name"] != "THESAME"]
    # a relative pronoun of seman refers to its antecedent ("THESAME КОТОРАЯ -> КОМПАНИИ"); in UD the antecedent is
    # the head of the relative clause (acl:relcl КОМПАНИИ -> ПРИОБРЕЛА): the top of the tree of the pronoun
    parent = {}
    for x in r["relations"]:
        if x["name"] != "THESAME":
            parent.setdefault(x["target_node"], x["source_node"])
    for x in r["relations"]:
        if x["name"] == "THESAME":
            top, seen = x["source_node"], set()
            while top in parent and top not in seen and parent[top] != x["target_node"]:
                seen.add(top)
                top = parent[top]
            rels.append((x["target_node"], top))
    # a copula node of seman ("СТАЛ -> Copul10 -> ВИЗИТ, ВЕХОЙ") is the copula verb, as in UD
    for x in r["relations"]:
        if x["target"].startswith("Copul") and not node_tokens[x["target_node"]]:
            node_tokens[x["target_node"]] = set(node_tokens[x["source_node"]])
    rels = [(a, b) for a, b in rels if node_tokens[a] != node_tokens[b] or a == b]
    mua = {}
    # the node numbers of a relation may go in the other direction than its strings ("METHOD MUA: , -> НАЧАЛА" is 6 -> 1)
    is_mua = [n.get("node_str", "").startswith("MUA") for n in r["nodes"]]
    for x in r["relations"]:
        if x["name"] == "" and is_mua[x["source_node"]] and not is_mua[x["target_node"]]:
            mua.setdefault(x["source_node"], []).append(x["target_node"])
    first = {}
    for n, members in mua.items():
        members.sort(key=lambda k: min(node_tokens[k]) if node_tokens[k] else 10**6)
        first[n] = members[0]
    out = []
    for a, b in rels:
        if a in mua and b in mua[a]:
            if b != first[a]: out.append((node_tokens[first[a]], node_tokens[b]))
            continue
        out.append((node_tokens[first.get(a, a)], node_tokens[first.get(b, b)]))
    return out



MONTHS = {"ЯНВАРЬ", "ФЕВРАЛЬ", "МАРТ", "АПРЕЛЬ", "МАЙ", "ИЮНЬ", "ИЮЛЬ", "АВГУСТ", "СЕНТЯБРЬ", "ОКТЯБРЬ", "НОЯБРЬ",
          "ДЕКАБРЬ"}

def merge_dates(r, node_tokens):
    # a date of seman is the month with its day ("PROPERT ИЮНЯ -> 13"); in UD the day is the head and the month is
    # flat ("13 <- июня"): the month node covers the day
    nodes = r["nodes"]
    for x in r["relations"]:
        a, b = x["source_node"], x["target_node"]
        if len(nodes[a]["words"]) == 1 and nodes[a]["words"][0]["lemma"] in MONTHS and \
                all(w["word"].isdigit() for w in nodes[b]["words"]) and nodes[b]["words"]:
            node_tokens[a] |= node_tokens[b]

def add_numeral_words(r, node_tokens, m):
    # a numeral of several words is one node of seman with the number of its last syntax word ("десять тысяч" is
    # "10000" at "тысяч", "830 тысяч" is "830000"); the free syntax words just before it belong to this node
    syn_words = r["syn_words"]
    used = {w["syn_word_no"] for nd in r["nodes"] for w in nd["words"]}
    for k, nd in enumerate(r["nodes"]):
        if len(nd["words"]) != 1:
            continue
        w = nd["words"][0]
        no = w["syn_word_no"]
        if not w.get("inner_morph", "").startswith("ЧИСЛ") or not (0 <= no < len(syn_words)) or \
                syn_words[no].upper() == w["word"]:
            continue
        j = no - 1
        while j >= 0 and j not in used and any(c.isalnum() for c in syn_words[j]):
            if j in m:
                node_tokens[k].add(m[j])
            j -= 1

def seman_pairs(sem, golds):
    out, errors = [], 0
    for s, g in zip(sem, golds):
        r = s.get("result")
        if not isinstance(r, dict) or "syn_words" not in r:
            errors += 1; out.append(([], [])); continue
        m = align(r["syn_words"], [t[0] for t in g])
        spans = align_spans(r["syn_words"], [t[0] for t in g], m)
        node_tokens = [node_token_set(nd, r["syn_words"], m, spans) for nd in r["nodes"]]
        add_numeral_words(r, node_tokens, m)
        merge_dates(r, node_tokens)
        rels = convert_mua(r, node_tokens)
        out.append((rels, [t for t in node_tokens if len(t) > 1]))
    return out, errors

def natasha_pairs(nat, golds):
    out = []
    for s, g in zip(nat, golds):
        m = align(s["tokens"], [t[0] for t in g])
        spans = align_spans(s["tokens"], [t[0] for t in g], m)
        out.append(([(token_sets([h], m, spans), token_sets([d], m, spans)) for d, h in enumerate(s["heads"])
                     if h >= 0 and d in m and h in m], [set(v) for v in spans.values()]))
    return out
