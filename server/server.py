#!/usr/bin/env python3
"""Abyss Arena friends + chat server. Standard library only (Python 3.8+).

Run:  python3 server.py [port]      (default port 7777)

Protocol (one text line per message):
  client -> server: HELLO <id> <nick> <kid 0/1> | ADD <id> | ACCEPT <id>
                    MSG <id> <text...> | EMO <id> <0-7>
  server -> client: FRIEND <id> <nick> <online> | REQ <id> <nick> | PRES <id> <online>
                    MSG <fromId> <text...> | EMO <fromId> <0-7> | OK | ERR <text>

NOTE: no passwords, no encryption, no moderation. Fine for friends on a private
server. Do NOT expose it to the open internet with children's accounts without
adding authentication, TLS and moderation.
"""
import asyncio
import json
import os
import re
import sys

DB_FILE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "friends.json")
db = {"nicks": {}, "friends": {}, "pending": {}}
online = {}  # id -> {"w": writer, "kid": bool}


def load_db():
    global db
    if os.path.exists(DB_FILE):
        try:
            with open(DB_FILE, "r", encoding="utf-8") as f:
                db = json.load(f)
        except Exception:
            pass
    for k in ("nicks", "friends", "pending"):
        db.setdefault(k, {})


def save_db():
    with open(DB_FILE, "w", encoding="utf-8") as f:
        json.dump(db, f)


async def send(uid, line):
    entry = online.get(uid)
    if not entry:
        return
    try:
        entry["w"].write((line + "\n").encode("utf-8"))
        await entry["w"].drain()
    except Exception:
        pass


def are_friends(a, b):
    return b in db["friends"].get(a, [])


async def push_friend(to_id, friend_id):
    nick = db["nicks"].get(friend_id, "?")
    await send(to_id, "FRIEND %s %s %d" % (friend_id, nick, 1 if friend_id in online else 0))


async def handle(reader, writer):
    uid = None
    try:
        while True:
            raw = await reader.readline()
            if not raw:
                break
            line = raw.decode("utf-8", errors="ignore").strip()
            if not line:
                continue
            parts = line.split(" ", 2)
            cmd = parts[0]

            if cmd == "HELLO" and len(parts) >= 3:
                rest = line.split(" ")
                if len(rest) < 4 or not re.fullmatch(r"\d{6}", rest[1]):
                    writer.write(b"ERR bad hello\n")
                    continue
                new_id = rest[1]
                nick = re.sub(r"[^A-Za-z0-9_]", "", rest[2])[:12] or "player"
                kid = rest[3] == "1"
                old = online.get(new_id)
                if old:
                    try:
                        old["w"].close()
                    except Exception:
                        pass
                uid = new_id
                online[uid] = {"w": writer, "kid": kid}
                db["nicks"][uid] = nick
                save_db()
                await send(uid, "OK")
                for fid in db["friends"].get(uid, []):
                    await push_friend(uid, fid)
                    await send(fid, "PRES %s 1" % uid)
                for pid in db["pending"].get(uid, []):
                    await send(uid, "REQ %s %s" % (pid, db["nicks"].get(pid, "?")))
                continue

            if uid is None:
                writer.write(b"ERR say HELLO first\n")
                continue

            if cmd == "ADD" and len(parts) >= 2:
                target = parts[1]
                if online[uid]["kid"]:
                    await send(uid, "ERR friends are disabled for this account")
                elif not re.fullmatch(r"\d{6}", target) or target not in db["nicks"]:
                    await send(uid, "ERR unknown id")
                elif target == uid:
                    await send(uid, "ERR that is you")
                elif are_friends(uid, target):
                    await send(uid, "ERR already friends")
                else:
                    pend = db["pending"].setdefault(target, [])
                    if uid not in pend:
                        pend.append(uid)
                        save_db()
                    if target in online and not online[target]["kid"]:
                        await send(target, "REQ %s %s" % (uid, db["nicks"][uid]))
                    await send(uid, "OK")

            elif cmd == "ACCEPT" and len(parts) >= 2:
                other = parts[1]
                pend = db["pending"].get(uid, [])
                if other in pend and not online[uid]["kid"]:
                    pend.remove(other)
                    db["friends"].setdefault(uid, [])
                    db["friends"].setdefault(other, [])
                    if other not in db["friends"][uid]:
                        db["friends"][uid].append(other)
                    if uid not in db["friends"][other]:
                        db["friends"][other].append(uid)
                    save_db()
                    await push_friend(uid, other)
                    await push_friend(other, uid)

            elif cmd == "MSG" and len(parts) >= 3:
                target, text = parts[1], parts[2][:200]
                if not are_friends(uid, target):
                    await send(uid, "ERR not friends")
                elif online[uid]["kid"] or (target in online and online[target]["kid"]):
                    await send(uid, "ERR chat disabled")
                elif target in online:
                    await send(target, "MSG %s %s" % (uid, text))

            elif cmd == "EMO" and len(parts) >= 3:
                target = parts[1]
                if are_friends(uid, target) and target in online and not online[uid]["kid"] \
                        and not online[target]["kid"] and parts[2].isdigit() and int(parts[2]) < 8:
                    await send(target, "EMO %s %s" % (uid, parts[2]))
    except Exception:
        pass
    finally:
        if uid and online.get(uid, {}).get("w") is writer:
            del online[uid]
            for fid in db["friends"].get(uid, []):
                await send(fid, "PRES %s 0" % uid)
        try:
            writer.close()
        except Exception:
            pass


async def main():
    port = int(sys.argv[1]) if len(sys.argv) > 1 else 7777
    load_db()
    server = await asyncio.start_server(handle, "0.0.0.0", port)
    print("Abyss Arena server listening on port %d" % port)
    async with server:
        await server.serve_forever()


if __name__ == "__main__":
    asyncio.run(main())
