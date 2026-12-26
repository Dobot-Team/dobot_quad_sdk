#!/usr/bin/env python3
"""原地转向精度验收 / 数据采集工具（内部测试用，不是示例）。

示例请看 ``high_level/python/examples/e8b_rotate_feedback.py``；本脚本用于跑场景、
采集数据、做验收报告，输出可直接贴进自测报告。

支持的场景：
  * 多角度精度（默认 ±90° / ±180°，``--full-turns`` 追加 ±360°）
  * 重复性 / 交替连续（``--repeat N``，``--alternate`` 交替执行）
  * 速度比对比（``--speed-ratios 10,30,60`` 按组统计）
  * 静置时间对比（``--settle 0.45``）

用法示例：

    # 基础精度（±90/±180 各 5 次）
    python utils/rotate_acceptance_test.py 10.30.15.213:50051 --repeat 5 --speed-ratio 15

    # 多圈
    python utils/rotate_acceptance_test.py <addr> --full-turns --repeat 3

    # 连续重复性（±90 交替 10 次）
    python utils/rotate_acceptance_test.py <addr> --angles 90,-90 --repeat 5 --alternate

    # 速度比对比（每组 3 次）
    python utils/rotate_acceptance_test.py <addr> --speed-ratios 10,30,60 --repeat 3

    # 过冲对比：加大静置时间
    python utils/rotate_acceptance_test.py <addr> --settle 0.45 --repeat 5

    # 诊断：多圈不收敛时看每条纠偏指令（放开预算）
    python utils/rotate_acceptance_test.py <addr> --full-turns --repeat 3 \
        --max-attempts 8 --timeout 90 --verbose

前置条件：已 ``cd high_level/python && pip install -e .``；机器人处于可转向状态
（点足 ``balance_stand`` / ``walk``；轮足需 ``wheel_loco``）。

退出码：0 全部达标；1 存在未达标；2 机型/环境不适用。
"""

import argparse
import math
import sys

from dobot_quad import RobotClient

DEFAULT_ANGLES = [90.0, -90.0, 180.0, -180.0]
FULL_TURN_ANGLES = [360.0, -360.0]


def parse_float_list(text):
    return [float(x) for x in text.replace(" ", "").split(",") if x]


def parse_int_list(text):
    return [int(x) for x in text.replace(" ", "").split(",") if x]


def build_sequence(angles, repeat, alternate):
    """Build the ordered list of target angles to execute."""
    if alternate:
        return [a for _ in range(repeat) for a in angles]
    return [a for a in angles for _ in range(repeat)]


def run_group(robot, targets, args, label):
    """Execute one group of turns and print its table. Returns the raw rows."""
    header = (f"{'target(deg)':>12} {'measured(deg)':>14} {'error(rad)':>11} "
              f"{'error(deg)':>10} {'cmds':>5} {'time(s)':>8}  status")
    print(f"\n--- {label} ---")
    print(header)
    print("-" * len(header))

    rows = []
    for target in targets:
        yaw0 = robot.get_yaw_rad()
        kwargs = {"tol": args.tol, "show_progress": args.verbose}
        if args.speed is not None:
            kwargs["speed_ratio"] = args.speed
        if args.settle is not None:
            kwargs["settle"] = args.settle
        if args.max_attempts is not None:
            kwargs["max_attempts"] = args.max_attempts
        if args.timeout is not None:
            kwargs["timeout"] = args.timeout

        res = robot.rotate_deg(target, **kwargs)
        measured = (
            math.degrees(res.achieved_rad - yaw0) if yaw0 is not None else float("nan")
        )
        rows.append((target, measured, res.error_rad, res.error_deg,
                     res.attempts, res.elapsed_s, res.ok))
        status = "OK" if res.ok else f"FAIL: {res.message}"
        print(f"{target:>12.1f} {measured:>14.2f} {res.error_rad:>11.4f} "
              f"{res.error_deg:>10.2f} {res.attempts:>5d} {res.elapsed_s:>8.2f}  {status}")

    passed = sum(1 for r in rows if r[6])
    errors = [abs(r[2]) for r in rows if not math.isnan(r[2])]
    print("-" * len(header))
    if errors:
        print(f"passed {passed}/{len(rows)} | max |error| = {max(errors):.4f} rad "
              f"({math.degrees(max(errors)):.2f} deg) | "
              f"mean |error| = {sum(errors) / len(errors):.4f} rad")
    else:
        print(f"passed {passed}/{len(rows)} | no valid measurement")
    return rows


def main():
    ap = argparse.ArgumentParser(description="In-place rotation acceptance / data collection")
    ap.add_argument("addr", nargs="?", default="192.168.5.2:50051", help="robot gRPC address")
    ap.add_argument("--angles", default=None,
                    help=f"comma separated angles in degrees (default {DEFAULT_ANGLES})")
    ap.add_argument("--full-turns", action="store_true", help="also test +-360 deg")
    ap.add_argument("--repeat", type=int, default=1, help="repeats per angle (default 1)")
    ap.add_argument("--alternate", action="store_true",
                    help="interleave angles instead of grouping them (repeatability runs)")
    ap.add_argument("--tol", type=float, default=0.1, help="tolerance in rad (default 0.1)")
    ap.add_argument("--speed-ratio", type=int, default=15,
                    help="speed ratio for the turns (default 15)")
    ap.add_argument("--speed-ratios", default=None,
                    help="comma separated speed ratios to compare, e.g. 10,30,60")
    ap.add_argument("--settle", type=float, default=None,
                    help="settle time in seconds (default: SDK value 0.35)")
    ap.add_argument("--max-attempts", type=int, default=None,
                    help="max commands per turn (default: auto from the angle, >=4)")
    ap.add_argument("--timeout", type=float, default=None,
                    help="per-turn timeout in seconds (default: auto from the angle, >=30)")
    ap.add_argument("--verbose", action="store_true",
                    help="print every correction step (SDK show_progress)")
    args = ap.parse_args()

    # Guard: make sure the repository package is the one being imported.
    if not hasattr(RobotClient, "rotate_deg"):
        import dobot_quad
        print("[FAIL] loaded dobot_quad has no rotate_deg(); the installed SDK is outdated.")
        print(f"       loaded from: {dobot_quad.__file__}")
        print("       fix: cd high_level/python && pip install -e .")
        return 2

    if args.angles:
        angles = parse_float_list(args.angles)
    else:
        angles = list(DEFAULT_ANGLES)
        if args.full_turns:
            angles += FULL_TURN_ANGLES

    robot = RobotClient(args.addr)
    robot.enable_safety_ready()

    if not robot.is_quad():
        print(f"[SKIP] this test targets the legged robot; robot_type={robot.get_robot_type()}")
        return 2

    print("Switching to balance_stand ...")
    res = robot.balance_stand()
    if not (res and getattr(res, "success", False)):
        print(f"[FAIL] cannot enter balance_stand: {getattr(res, 'message', '')}")
        return 1

    print(f"tol = {args.tol:.3f} rad ({math.degrees(args.tol):.2f} deg), "
          f"repeat = {args.repeat}, alternate = {args.alternate}, "
          f"settle = {args.settle if args.settle is not None else 'default(0.35)'}, "
          f"max_attempts = {args.max_attempts or 'auto'}, "
          f"timeout = {str(args.timeout) + 's' if args.timeout else 'auto'}, "
          f"speed_ratio = {args.speed_ratios or args.speed_ratio}")

    targets = build_sequence(angles, max(1, args.repeat), args.alternate)

    all_rows = []
    if args.speed_ratios:
        for ratio in parse_int_list(args.speed_ratios):
            args.speed = ratio
            all_rows += run_group(robot, targets, args, f"speed_ratio = {ratio}")
    else:
        args.speed = args.speed_ratio
        all_rows += run_group(robot, targets, args, f"speed_ratio = {args.speed_ratio}")

    passed = sum(1 for r in all_rows if r[6])
    errors = [abs(r[2]) for r in all_rows if not math.isnan(r[2])]
    print(f"\nTOTAL passed {passed}/{len(all_rows)}", end="")
    if errors:
        print(f" | max |error| = {max(errors):.4f} rad ({math.degrees(max(errors)):.2f} deg)"
              f" | mean |error| = {sum(errors) / len(errors):.4f} rad")
    else:
        print(" | no valid measurement")

    return 0 if passed == len(all_rows) and all_rows else 1


if __name__ == "__main__":
    sys.exit(main())
