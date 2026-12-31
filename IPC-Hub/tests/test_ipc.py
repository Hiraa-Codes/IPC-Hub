"""Integration tests use the real compiled Linux C program, not mocks."""
import json
import re
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BIN = ROOT / "bin/ipc_hub"
PASSED = []

def check(label, condition):
    if not condition:
        raise AssertionError(label)
    PASSED.append(label)
    print("PASS:", label)

def events(module, action, rows):
    return [r for r in rows if r["module"] == module and r["action"] == action]

def run(*args, expected_status=0):
    with tempfile.TemporaryDirectory() as tmp:
        log = Path(tmp) / "activity.jsonl"
        result = subprocess.run([str(BIN), "--log", str(log), *map(str,args)],
                                cwd=ROOT, capture_output=True, text=True, timeout=12)
        if result.returncode != expected_status:
            raise AssertionError(f"{args}: exit {result.returncode}\n{result.stderr}")
        rows = [json.loads(line) for line in log.read_text().splitlines()] if log.exists() else []
        if expected_status==0:
            assert rows[0]["action"]=="RUN_START"
            assert rows[-1]["action"]=="RUN_COMPLETE"
            assert all(set(r)=={"time","pid","module","action","status","detail"} for r in rows)
        else:
            assert not rows
        return rows

def check_cleanup(rows):
    for kind, flag in (("shmid","-m"),("msqid","-q"),("semid","-s")):
        ids=set()
        for row in rows:
            if row["action"].startswith("CREATE"):
                ids.update(int(x) for x in re.findall(rf"\b{kind}=(\d+)", row["detail"]))
        listing=subprocess.check_output(["ipcs",flag],text=True)
        existing={int(m.group(1)) for line in listing.splitlines()
                  if (m:=re.match(r"^0x[0-9a-fA-F]+\s+(\d+)\s",line))}
        check(f"{kind} objects removed after run", bool(ids) and ids.isdisjoint(existing))

def main():
    rows = run("all")
    modules = {"process","pipe","shared","queue","semaphore","race"}
    check("all six demonstrations report PASS",
          {r["module"] for r in rows if r["action"]=="PASS"}==modules)
    parent=rows[0]["pid"]
    check("fork creates a distinct child PID",
          events("process","CHILD_RUNNING",rows)[0]["pid"]!=parent)
    check("pipe default payload and separate receiver",
          events("pipe","SEND",rows)[0]["detail"]==events("pipe","RECEIVE",rows)[0]["detail"]
          and events("pipe","RECEIVE",rows)[0]["pid"]!=parent)
    check("shared memory initial and updated values",
          [r["detail"] for r in events("shared","READ",rows)]==["value=100","value=200"])
    check("queue pending count and FIFO payloads",
          [r["detail"] for r in events("queue","PENDING",rows)]==["pending=3","pending=0"]
          and [r["detail"] for r in events("queue","DEQUEUE",rows)]==["Hello","How are you?","Task completed"])
    blocked=events("semaphore","BLOCKED",rows)[0]
    acquires=events("semaphore","ACQUIRE",rows)
    releases=events("semaphore","RELEASE",rows)
    check("kernel confirms waiting child before parent releases",
          "GETNCNT=1" in blocked["detail"] and rows.index(acquires[0])<rows.index(blocked)
          <rows.index(releases[0])<rows.index(acquires[1])<rows.index(releases[1])
          and acquires[0]["pid"]!=acquires[1]["pid"])
    check("deterministic race result: unlocked=1, locked=2",
          "actual=1" in events("race","UNLOCKED_RESULT",rows)[0]["detail"] and
          "actual=2" in events("race","LOCKED_RESULT",rows)[0]["detail"])
    check_cleanup(rows)
    payload='Unicode ✓, quote " and backslash \\ and newline\nsecond line'
    rows=run("pipe",payload)
    check("custom pipe payload survives JSON encoding",
          events("pipe","RECEIVE",rows)[0]["detail"]==payload)
    rows=run("shared",-123,2147483647)
    check("custom signed integer values",
          [r["detail"] for r in events("shared","READ",rows)]==["value=-123","value=2147483647"])
    messages=[f"Message {i}" for i in range(10)]
    rows=run("queue",*messages)
    check("ten custom messages retrieved in FIFO order",
          [r["detail"] for r in events("queue","DEQUEUE",rows)]==messages)
    check("boundary message of 200 bytes", events("pipe","RECEIVE",run("pipe","a"*200))[0]["detail"]=="a"*200)
    for args in [("pipe","a"*201),("pipe",""),("shared","bad","1"),("queue",*["x"]*11),("UNKNOWN",)]:
        run(*args,expected_status=2)
    check("invalid input rejected with exit code 2", True)
    for _ in range(3):
        rows=run("race")
        assert "actual=1" in events("race","UNLOCKED_RESULT",rows)[0]["detail"]
        assert "actual=2" in events("race","LOCKED_RESULT",rows)[0]["detail"]
    check("race comparison repeatable across three additional runs",True)
    print(f"\n{len(PASSED)}/{len(PASSED)} checks passed.")

if __name__=="__main__":
    main()
