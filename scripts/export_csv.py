#!/usr/bin/env python3
"""
Non-src/ post-processing utility:
Parses stdout from bin/scheduler (via scripts/run_workload.sh) and exports
structured CSV datasets under docs/data/ for tables, charts, and Gantt pipelines.
"""

import csv
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DATA_DIR = ROOT / "docs" / "data"


def parse_scheduler_output(raw: str):
    comparison = []
    per_process = []
    gantt_rows = []

    # Parse Algorithmic Comparison Summary table
    in_summary = False
    for line in raw.splitlines():
        if "Algorithmic Comparison Summary" in line:
            in_summary = True
            continue
        if in_summary:
            if line.startswith("===="):
                if comparison:
                    break
                continue
            m = re.match(r"^(.+?)\s+(\d+\.\d{2})\s+(\d+\.\d{2})\s+(\d+\.\d{4})\s*$", line)
            if m:
                comparison.append({
                    "algorithm": m.group(1).strip(),
                    "avg_waiting_time": m.group(2),
                    "avg_turnaround_time": m.group(3),
                    "throughput": m.group(4),
                })

    # Parse per-algorithm sections
    algo_blocks = re.split(r"\n-{40,}\nAlgorithm:\s+", raw)
    for block in algo_blocks[1:]:
        lines = block.splitlines()
        algo_name = lines[0].strip()

        # Per-process table rows (either 6 columns or 7 columns with Priority)
        for line in lines:
            m7 = re.match(r"^P(\d+)\s+(\d+)\s+(\d+)\s+(\d+)\s+(\d+)\s+(\d+)\s+(\d+)\s*$", line.strip())
            m6 = re.match(r"^P(\d+)\s+(\d+)\s+(\d+)\s+(\d+)\s+(\d+)\s+(\d+)\s*$", line.strip())
            if m7:
                per_process.append({
                    "algorithm": algo_name,
                    "pid": f"P{m7.group(1)}",
                    "arrival_time": m7.group(2),
                    "burst_time": m7.group(3),
                    "priority": m7.group(4),
                    "completion_time": m7.group(5),
                    "turnaround_time": m7.group(6),
                    "waiting_time": m7.group(7),
                })
            elif m6:
                per_process.append({
                    "algorithm": algo_name,
                    "pid": f"P{m6.group(1)}",
                    "arrival_time": m6.group(2),
                    "burst_time": m6.group(3),
                    "priority": "",
                    "completion_time": m6.group(4),
                    "turnaround_time": m6.group(5),
                    "waiting_time": m6.group(6),
                })

        # Parse Mermaid block segments if present
        m_merm = re.search(r"```mermaid\n(.*?)\n```", block, flags=re.DOTALL)
        if m_merm:
            cur_time = 0
            seg_idx = 0
            for ml in m_merm.group(1).splitlines():
                ml = ml.strip()
                # Match either ":s0, 0, 4s" or ":crit, s1, after s0, 1s"
                m_first = re.match(r"^(\S+)\s+:(?:crit,\s*)?s\d+,\s*(\d+),\s*(\d+)s$", ml)
                m_next = re.match(r"^(\S+)\s+:(?:crit,\s*)?s\d+,\s*after\s+s\d+,\s*(\d+)s$", ml)
                if m_first:
                    label, start, dur = m_first.group(1), int(m_first.group(2)), int(m_first.group(3))
                    cur_time = start + dur
                    gantt_rows.append({
                        "algorithm": algo_name,
                        "segment_index": seg_idx,
                        "label": label,
                        "start_time": start,
                        "end_time": cur_time,
                        "duration": dur,
                    })
                    seg_idx += 1
                elif m_next:
                    label, dur = m_next.group(1), int(m_next.group(2))
                    start = cur_time
                    cur_time = start + dur
                    gantt_rows.append({
                        "algorithm": algo_name,
                        "segment_index": seg_idx,
                        "label": label,
                        "start_time": start,
                        "end_time": cur_time,
                        "duration": dur,
                    })
                    seg_idx += 1

    return comparison, per_process, gantt_rows


def write_csv(path: Path, fieldnames, rows):
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=fieldnames)
        w.writeheader()
        w.writerows(rows)


def main():
    if len(sys.argv) > 1 and Path(sys.argv[1]).is_file():
        raw = Path(sys.argv[1]).read_text()
    else:
        proc = subprocess.run(
            [str(ROOT / "scripts" / "run_workload.sh"), "--mermaid"],
            cwd=ROOT,
            env=dict(os.environ, QUANTUM="3"),
            capture_output=True,
            text=True,
            check=True,
        )
        raw = proc.stdout

    comparison, per_process, gantt_rows = parse_scheduler_output(raw)

    write_csv(
        DATA_DIR / "comparison.csv",
        ["algorithm", "avg_waiting_time", "avg_turnaround_time", "throughput"],
        comparison,
    )
    write_csv(
        DATA_DIR / "per_process_metrics.csv",
        ["algorithm", "pid", "arrival_time", "burst_time", "priority", "completion_time", "turnaround_time", "waiting_time"],
        per_process,
    )
    write_csv(
        DATA_DIR / "gantt_segments.csv",
        ["algorithm", "segment_index", "label", "start_time", "end_time", "duration"],
        gantt_rows,
    )

    print(f"Exported {len(comparison)} comparison rows, {len(per_process)} process rows, {len(gantt_rows)} Gantt segments to {DATA_DIR}")


if __name__ == "__main__":
    main()
