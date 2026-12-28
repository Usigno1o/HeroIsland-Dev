"""Offline Chinese concept/character retrieval. One JSON line in and out."""
import base64
import json
import math
import random
import re
import sys
import unicodedata
from collections import Counter
from pathlib import Path

DATA = json.loads(Path(__file__).with_name("corpus.json").read_text(encoding="utf-8-sig"))
ALIASES = {term: key for key, words in DATA["concepts"].items() for term in words}
MATCH = re.compile("|".join(map(re.escape, sorted(ALIASES, key=len, reverse=True))))

def vector(text):
    text = re.sub(r"[\W_]+", "", unicodedata.normalize("NFKC", text).lower())
    if text == "在":
        text = "在吗"
    if text.isascii() and text not in ALIASES:
        return {}
    features = Counter("c:" + ALIASES[m.group()] for m in MATCH.finditer(text))
    if len(features)>1:
        features.pop("c:greet", None)
    for term in features:
        features[term] = 5 if term != "c:greet" else 3
    features.update(set(text[i:i+2] for i in range(len(text)-1)))
    length = math.sqrt(sum(v*v for v in features.values()))
    return {k:v/length for k,v in features.items()}

INDEX = [(key, vector(q)) for key, qs in DATA["examples"].items() for q in qs]
def retrieve(text):
    query = vector(text)
    score, intent = max((sum(query.get(k, 0)*v for k,v in row.items()), key)
                        for key,row in INDEX)
    return intent if score >= .48 else "unknown"

def answer(text, profile, mode, place, level):
    key = retrieve(text)
    tone = DATA["profiles"].get(profile, DATA["profiles"]["balanced"])
    location = DATA["maps"].get(str(place), "地图"+str(place))
    action = random.choice(DATA["states"][mode]).format(map=location)
    if key in DATA["short"]:
        reply = random.choice(DATA["short"][key])
    elif key == "place":
        reply = "我在"+location+"，正打着呢。" if mode == "fight" else "我在"+location+"，怎么啦？"
    elif key == "level":
        reply = f"我{level}级，"+action+"。"
    elif key in ("greet", "activity"):
        reply = tone[0]+("" if tone[0][-1] in "。？！" else "。")+action+"。"
    elif key == "team" and mode in ("fight","dead","aid","market","travel","town"):
        reply = action+"，晚点再组吧。"
    else:
        reply = action+"。"+tone[{"team":1,"trade":2,"help":3}[key]]
    return key, reply

def process(obj):
    text = base64.b64decode(obj["body"], validate=True).decode("gbk")
    intent, reply = answer(text, obj["profile"], obj["mode"], obj["map"], obj["level"])
    return {"key":obj["key"], "intent":intent,
            "body":base64.b64encode(reply.encode("gbk")).decode("ascii")}

if __name__ == "__main__":
    print(json.dumps({"ready": True, "python": sys.version.split()[0]}), flush=True)
    for line in sys.stdin.buffer:
        try:
            result = process(json.loads(line))
        except (KeyError, ValueError, TypeError):
            result = {"error":True}
        print(json.dumps(result), flush=True)
