"""The comparison of AOT seman and Natasha with SynTagRus (UD): unlabeled relations between content words, undirected
(the direction of a semantic relation is often not syntactic). The conventions of seman are converted to UD:
a coordination node (MUA) -> the first member heads the others, a copula node (Copul) -> the copula verb, an analytical
form ("БЫЛИ-НАМЕЧЕНЫ") covers both words, the lexical functions (Oper1 РОЛЬ -> ИГРАЮТ) are relations, the deleted "то" of
"о том, что" is between the host and the clause."""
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
    # an analytical form is one word of seman ("БЫЛИ-НАМЕЧЕНЫ", "БЫЛ-ДОЛЖЕН") with the number of one of its syntax
    # words; the parts can go in any order in the text ("должен был"), each part is the nearest syntax word
    out = set()
    for w in nd["words"]:
        no = w["syn_word_no"]
        parts = w["word"].split("-")
        nos = [no]
        if len(parts) > 1 and 0 <= no < len(syn_words) and syn_words[no].upper() != w["word"]:
            for part in parts:
                cands = [k for k in range(max(0, no - 4), min(len(syn_words), no + 5))
                         if syn_words[k].upper().replace("Ё", "Е") == part.replace("Ё", "Е") and k not in nos]
                if cands:
                    nos.append(min(cands, key=lambda k: abs(k - no)))
        out |= token_sets(nos, m, spans)
    return out

def convert_mua(r, node_tokens):
    # a coordination node of seman ("MUA: И" -> its members) to UD: the first member is the head of the other members
    # and takes the relations of the coordination node
    # the garbage collector of seman: the words without a host hung on the top of their clause (garbage_relations),
    # not edges of the semantic graph, but in UD every word has a head
    rels = [(x["source_node"], x["target_node"])
            for x in r["relations"] + r.get("lex_functs", []) + r.get("garbage_relations", [])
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
    # the copula "быть" and the zero copula (an empty node "ЕСТЬ") are function words in UD (cop): the nominal predicate
    # (S-ACT) is the head of the clause and takes the subject and the circumstances ("ученые <- представителями")
    # The existential "быть" ("есть примеры": only S-ACT, no F-ACT) is a verb in UD.
    has_subject = {x["source_node"] for x in r["relations"] if x["name"] == "F-ACT"}
    for x in r["relations"]:
        n = x["source_node"]
        words = r["nodes"][n]["words"]
        if x["name"] == "S-ACT" and n in has_subject and \
                (not node_tokens[n] or (len(words) == 1 and words[0]["lemma"] == "БЫТЬ")):
            node_tokens[n] = set(node_tokens[x["target_node"]])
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

# the prepositional oborots of AOT that are free phrases in SynTagRus ("в середине века": века <- середине, not fixed
# as "в течение"), with the number of the head word of the oborot; taken from the train part of SynTagRus (at least
# 80% of the uses are free with this head)
FREE_OBOROTS = {
    "без учета": 1,
    "в адрес": 1,
    "в деле": 1,
    "в зависимости от": 1,
    "в защиту": 1,
    "в знак": 1,
    "в интересах": 1,
    "в лице": 1,
    "в момент": 1,
    "в направлении": 1,
    "в начале": 1,
    "в области": 1,
    "в ожидании": 1,
    "в ответ на": 1,
    "в отсутствие": 1,
    "в плане": 1,
    "в поддержку": 1,
    "в пользу": 1,
    "в преддверии": 1,
    "в пределах": 1,
    "в присутствии": 1,
    "в продолжение": 1,
    "в противовес": 1,
    "в процессе": 1,
    "в размере": 1,
    "в рамках": 1,
    "в свете": 1,
    "в середине": 1,
    "в случае": 1,
    "в сопровождении": 1,
    "в состоянии": 1,
    "в сочетании с": 1,
    "в сравнении с": 1,
    "в сфере": 1,
    "в ущерб": 1,
    "в форме": 1,
    "в целях": 1,
    "в части": 1,
    "в честь": 1,
    "в числе": 1,
    "вместе с": 0,
    "вне зависимости от": 1,
    "вниз по": 0,
    "во имя": 1,
    "вслед за": 0,
    "за пределами": 1,
    "задолго до": 0,
    "из числа": 1,
    "исходя из": 0,
    "к концу": 1,
    "как следствие": 1,
    "на базе": 1,
    "на грани": 1,
    "на краю": 1,
    "на основании": 1,
    "на основе": 1,
    "на протяжении": 1,
    "на стороне": 1,
    "на тему": 1,
    "начиная с": 0,
    "не считая": 1,
    "независимо от": 0,
    "незадолго до": 0,
    "одновременно с": 0,
    "от имени": 1,
    "отдельно от": 0,
    "по адресу": 1,
    "по вопросам": 1,
    "по вопросу": 1,
    "по истечении": 1,
    "по причине": 1,
    "по просьбе": 1,
    "по прошествии": 1,
    "по пути": 1,
    "по части": 1,
    "под видом": 1,
    "при виде": 1,
    "при наличии": 1,
    "при отсутствии": 1,
    "при поддержке": 1,
    "при участии": 1,
    "применительно к": 0,
    "рядом с": 0,
    "с использованием": 1,
    "с позиции": 1,
    "с применением": 1,
    "с точки зрения": 1,
    "с участием": 1,
    "с учетом": 1,
    "с целью": 1,
    "со скоростью": 1,
    "совместно с": 0,
    "сроком на": 0,
}

def convert_selective(r):
    # a selective group of seman ("один из студентов": СТУДЕНТОВ -> ОДИН, SUB УШЕЛ -> СТУДЕНТОВ) to UD, where the
    # numeral is the head (nsubj ушел -> один, nmod один -> студентов): the relations of the noun go to the numeral
    for x in r["relations"]:
        if x.get("syntax_rel") != "ЭЛЕКТ_ИГ":
            continue
        noun, num = x["source_node"], x["target_node"]
        for y in r["relations"]:
            # THESAME: seman has chosen the antecedent of a relative pronoun by agreement ("одну из стран, которые")
            if y is not x and y["target_node"] == noun and y["source_node"] != num and y["name"] not in ("PROPERT", "THESAME"):
                y["target_node"] = num

def convert_specif(r):
    # BuildCircumsChains links adjacent circumstances in a chain ("в 1794 году в Мадрасе": TIME ВЫШЛА -> ГОДУ,
    # SPECIF ГОДУ -> МАДРАСЕ); in UD every circumstance of the chain depends on the host of the first one.
    # A chain started by an adverb is kept: UD has "уже" -> "году" in "уже в 1512 году", "пространстве" -> "везде"
    for x in r["relations"]:
        if x["name"] != "SPECIF" or x.get("syntax_rel") or r["nodes"][x["source_node"]].get("morph", "").startswith("Н "):
            continue
        src, seen = x["source_node"], set()
        while src not in seen:
            seen.add(src)
            h = next((y for y in r["relations"] if y["target_node"] == src and y is not x
                      and y["name"] in ("TIME", "LOK", "SPECIF")), None)
            if h is None:
                break
            if h["name"] != "SPECIF" or h.get("syntax_rel"):
                x["source_node"] = h["source_node"]
                break
            src = h["source_node"]

COORD_RELS = {"AND", "ISCONNECTED"}

def convert_coord_chains(r):
    # seman links coordinated clauses in a chain ("сбит, взлетели и рассыпались": AND СБИТ -> ВЗЛЕТЕЛИ,
    # AND ВЗЛЕТЕЛИ -> РАССЫПАЛИ); in UD every conjunct depends on the first one (conj сбит -> рассыпались)
    for x in r["relations"]:
        if x["name"] not in COORD_RELS:
            continue
        src, seen = x["source_node"], set()
        while src not in seen:
            seen.add(src)
            h = next((y for y in r["relations"] if y["target_node"] == src and y is not x and y["name"] in COORD_RELS),
                     None)
            if h is None:
                break
            src = h["source_node"]
        x["source_node"] = src

def convert_free_oborots(r, rels, m):
    # seman makes "в середине" the preposition of the next node (TIME ПАЛО -> ВЕКА); in UD the head word of the oborot
    # takes the relation of the host and heads the node
    syn = [w.lower().replace("ё", "е") for w in r["syn_words"]]
    covered = {w["syn_word_no"] for nd in r["nodes"] for w in nd["words"]}
    first = {}
    for nd in r["nodes"]:
        if "preposition" in nd:
            no = min(w["syn_word_no"] for w in nd["words"])
            first[no] = nd
    out = list(rels)
    for i in range(len(syn)):
        for ob, h in FREE_OBOROTS.items():
            w = ob.split()
            if syn[i:i + len(w)] != w or i + h in covered or i + h not in m:
                continue
            x = next((first[k] for k in range(i + len(w), min(i + len(w) + 6, len(syn))) if k in first), None)
            if x is None:
                continue
            tx = {m[k] for k in [x_w["syn_word_no"] for x_w in x["words"]] if k in m}
            if not tx:
                continue
            c = {m[i + h]}
            out = [(hs, c) if ds == tx and not (hs & c) else (hs, ds) for hs, ds in out]
            out.append((c, tx))
    return out

TOT_FORMS = {"то", "того", "тому", "тем", "том"}
TOT_CONJS = {"что", "чтобы", "как", "когда", "где", "куда", "откуда", "почему", "зачем", "кто", "ли", "сколько", "насколько"}

def convert_deleted_tot(r, rels, m):
    # seman deletes "то" of "о том, что" and links the host with the root of the clause (МИФ -THEME-> ЗАВОЮЮТ,
    # TryClauseCHTO_TOT_Dop); in UD "том" depends on the host and the root of the clause on "том": the relation that
    # crosses "то" from the nearest word to its left is split in two
    syn = [w.lower().replace("ё", "е") for w in r["syn_words"]]
    covered = {w["syn_word_no"] for nd in r["nodes"] for w in nd["words"]}
    out = list(rels)
    for i in range(len(syn) - 2):
        if syn[i] not in TOT_FORMS or syn[i + 1] != "," or syn[i + 2] not in TOT_CONJS or i in covered or i not in m:
            continue
        t, after = m[i], m.get(i + 2)
        if after is None:
            continue
        best = None
        for k, (hs, ds) in enumerate(out):
            for left, right in ((hs, ds), (ds, hs)):
                if left and right and max(left) < t and min(right) > after:
                    key = (t - max(left), min(right) - after)
                    if best is None or key < best[0]:
                        best = (key, k, left, right)
        if best:
            _, k, left, right = best
            out[k:k + 1] = [(left, {t}), ({t}, right)]
    return out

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
        convert_selective(r)
        convert_specif(r)
        convert_coord_chains(r)
        rels = convert_mua(r, node_tokens)
        rels = convert_free_oborots(r, rels, m)
        rels = convert_deleted_tot(r, rels, m)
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
