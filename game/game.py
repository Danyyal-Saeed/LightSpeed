import argparse
import csv
import os
import time
from pathlib import Path

os.environ.setdefault("PYGAME_HIDE_SUPPORT_PROMPT", "1")
import pygame
import serial

FIELDS = ["sent", "received", "bad", "average", "minimum", "maximum", "elapsed"]
RATES = [100, 250, 500, 1000, 2000]


def clamp(value, low, high):
    return max(low, min(high, value))


def serve(s, to_right=True):
    s["x"] = s["y"] = 0.0
    s["vx"] = s["speed"] if to_right else -s["speed"]
    s["vy"] = s["speed"] * 0.4


def new_game(rate):
    s = dict(
        left=0.0,
        right=0.0,
        left_score=0,
        right_score=0,
        speed=clamp(0.6 * rate / 1000, 0.12, 0.7),
        moving=True,
    )
    serve(s)
    return s


def bounce(s, paddle, to_right):
    s["vx"] = s["speed"] if to_right else -s["speed"]
    s["vy"] = clamp(
        (s["y"] - paddle) * s["speed"] / 0.2,
        -s["speed"],
        s["speed"],
    )
    if abs(s["vy"]) < s["speed"] * 0.1:
        s["vy"] = s["speed"] * 0.1


# Keyboard movement, collisions, and scoring.
def update(s, dt, role, linked, keys, focused):
    if focused:
        direction = int(keys[pygame.K_w]) - int(keys[pygame.K_s])
        paddle = "right" if role == "B" else "left"

        s[paddle] = clamp(
            s[paddle] + direction * 1.2 * dt, -0.8, 0.8
        )

        if role == "L":
            arrows = int(keys[pygame.K_UP]) - int(keys[pygame.K_DOWN])
            s["right"] = clamp(
                s["right"] + arrows * 1.2 * dt, -0.8, 0.8
            )

        if role != "B" and keys[pygame.K_r]:
            s["left_score"] = s["right_score"] = 0
            serve(s)

    if (
        not linked
        or not s["moving"]
        or max(s["left_score"], s["right_score"]) >= 9
    ):
        return

    old_x = s["x"]
    s["x"] += s["vx"] * dt
    s["y"] += s["vy"] * dt

    if s["y"] > 0.975:
        s["y"], s["vy"] = 1.95 - s["y"], -abs(s["vy"])

    if s["y"] < -0.975:
        s["y"], s["vy"] = -1.95 - s["y"], abs(s["vy"])

    # B predicts movement between updates from A.
    if role == "B":
        s["x"] = clamp(s["x"], -0.984, 0.984)
        return

    if (
        s["vx"] < 0
        and old_x - 0.016 >= -0.85
        and s["x"] - 0.016 <= -0.85
        and abs(s["y"] - s["left"]) <= 0.225
    ):
        s["x"] = -0.834
        bounce(s, s["left"], True)

    if (
        s["vx"] > 0
        and old_x + 0.016 <= 0.85
        and s["x"] + 0.016 >= 0.85
        and abs(s["y"] - s["right"]) <= 0.225
    ):
        s["x"] = 0.834
        bounce(s, s["right"], False)

    if s["x"] < -1.016:
        s["right_score"] += 1
        serve(s, True)

    if s["x"] > 1.016:
        s["left_score"] += 1
        serve(s, False)


# Convert coordinates between -1..1 and a single byte.
def pack(value):
    return int((clamp(value, -1, 1) + 1) * 127.5 + 0.5)


def unpack(value):
    return value / 127.5 - 1


# These five bytes match the C++ version's packet format.
def encode(s, role, linked):
    if role == "B":
        return [pack(s["right"]), 0, 0, 0, 0]

    vertical = int(
        clamp(s["vy"] / s["speed"], -1, 1) * 31 + 31.5
    )
    flags = vertical | (64 if s["vx"] > 0 else 0)

    if linked and max(s["left_score"], s["right_score"]) < 9:
        flags |= 128

    return [
        pack(s["x"]),
        pack(s["y"]),
        pack(s["left"]),
        s["left_score"] | (s["right_score"] << 4),
        flags,
    ]


def decode(s, data, role):
    if role == "A":
        s["right"] = clamp(unpack(data[0]), -0.8, 0.8)
        return

    s["x"], s["y"] = unpack(data[0]), unpack(data[1])
    s["left"] = clamp(unpack(data[2]), -0.8, 0.8)
    s["left_score"] = data[3] & 15
    s["right_score"] = (data[3] >> 4) & 15
    s["vx"] = s["speed"] if data[4] & 64 else -s["speed"]
    s["vy"] = ((data[4] & 63) - 31) * s["speed"] / 31
    s["moving"] = bool(data[4] & 128)


def draw(screen, font, small, s, status):
    screen.fill((6, 9, 14))

    def box(x1, y1, x2, y2):
        return pygame.Rect(
            round((x1 + 1) * 400),
            round((1 - y2) * 250),
            round((x2 - x1) * 400),
            round((y2 - y1) * 250),
        )

    for y in range(0, 500, 33):
        pygame.draw.rect(screen, (64, 77, 102), (398, y, 4, 15))

    pygame.draw.rect(
        screen, "white",
        box(-0.9, s["left"] - 0.2, -0.85, s["left"] + 0.2),
    )
    pygame.draw.rect(
        screen, "white",
        box(0.85, s["right"] - 0.2, 0.9, s["right"] + 0.2),
    )
    pygame.draw.rect(
        screen, "white",
        box(
            s["x"] - 0.016, s["y"] - 0.025,
            s["x"] + 0.016, s["y"] + 0.025,
        ),
    )

    score = font.render(
        f'{s["left_score"]} : {s["right_score"]}', True, "white"
    )
    screen.blit(score, score.get_rect(center=(400, 28)))

    screen.blit(
        small.render(status, True, (170, 190, 210)), (12, 476)
    )

    if max(s["left_score"], s["right_score"]) >= 9:
        winner = "A" if s["left_score"] >= 9 else "B"
        text = font.render(
            f"{winner} wins! R on A to reset", True, "white"
        )
        screen.blit(text, text.get_rect(center=(400, 225)))

    pygame.display.flip()


# USB serial connection to the ESP32.
def open_port(name):
    port = serial.Serial(
        baudrate=115200, timeout=0, write_timeout=0.05
    )
    port.port = name
    port.dtr = port.rts = False

    try:
        port.open()
        time.sleep(1.5)
        port.reset_input_buffer()
        port.reset_output_buffer()
        return port
    except Exception:
        port.close()
        raise


def send(port, text):
    data = text.encode("ascii")
    if port.write(data) != len(data):
        raise serial.SerialException("Incomplete serial write")


def read_lines(port, pending):
    pending += port.read(min(port.in_waiting, 4096))

    if len(pending) > 4096:
        return [], b""

    pieces = pending.split(b"\n")
    lines = [
        p.decode("ascii", errors="ignore").strip()
        for p in pieces[:-1]
    ]
    return lines, pieces[-1]


def parse_report(line):
    p = line.split()

    try:
        if len(p) == 3 and p[0] == "READY" and p[1] in ("A", "B"):
            return "READY", (p[1], int(p[2]))

        if len(p) == 7 and p[0] == "R":
            values = list(map(int, p[1:]))
            if all(0 <= n <= 255 for n in values):
                return "R", values[1:]

        if len(p) == 8 and p[0] == "STAT":
            values = list(map(int, p[1:]))
            if (
                all(0 <= n <= 0xFFFFFFFF for n in values)
                and values[1] <= values[0]
            ):
                return "STAT", dict(zip(FIELDS, values))
    except ValueError:
        pass

    return None, None


# Save measurements reported by board A.
def save_results(stats, rate, mode):
    if not stats["sent"]:
        return

    elapsed = stats["elapsed"] / 1000
    failed = 100 * (
        stats["sent"] - stats["received"]
    ) / stats["sent"]

    payload = stats["received"] * 5 / elapsed if elapsed else 0
    latency = [
        stats[k] / 1000 for k in ("average", "minimum", "maximum")
    ]

    if not stats["received"]:
        latency = ["", "", ""]

    path = Path("results_python.csv")
    header = not path.exists() or path.stat().st_size == 0

    with path.open("a", newline="", encoding="utf-8") as file:
        writer = csv.writer(file)

        if header:
            writer.writerow([
                "mode", "bit_rate", "sent", "returned",
                "failed_percent", "mean_RTT_ms", "min_RTT_ms",
                "max_RTT_ms", "forward_payload_Bps", "seconds",
            ])

        writer.writerow([
            mode, rate, stats["sent"], stats["received"], failed,
            *latency, payload, elapsed,
        ])

    print(
        f'Saved {path}: {stats["received"]}/{stats["sent"]} '
        "successful round trips."
    )

    if not stats["received"]:
        print("NO LINK: latency was not measured.")


def main():
    parser = argparse.ArgumentParser(
        description="LightSpeed Pong: Python version"
    )
    parser.add_argument(
        "role", nargs="?", type=str.upper,
        choices=["L", "A", "B"], default="L",
    )
    parser.add_argument("port", nargs="?")
    parser.add_argument(
        "rate", nargs="?", type=int, choices=RATES, default=1000
    )
    parser.add_argument(
        "mode", nargs="?", choices=["play", "test"], default="play"
    )
    parser.add_argument("seconds", nargs="?", type=int, default=60)
    args = parser.parse_args()

    if args.role != "L" and not args.port:
        parser.error(
            "A and B need a COM port, for example: A COM6 1000"
        )
    if args.mode == "test" and args.role == "L":
        parser.error("Test mode needs A or B and an ESP32")
    if not 10 <= args.seconds <= 3600:
        parser.error("Test duration must be between 10 and 3600 seconds")

    test = args.mode == "test"
    s = new_game(1000 if args.role == "L" else args.rate)
    stats = dict.fromkeys(FIELDS, 0)

    port, pending = None, b""
    ready = args.role == "L"
    started = None

    last_receive = -100.0
    last_config = last_data = last_print = -10.0
    pattern = 0

    try:
        if args.role != "L":
            port = open_port(args.port)

        if not test:
            pygame.display.init()
            pygame.font.init()
            screen = pygame.display.set_mode((800, 500))
            pygame.display.set_caption("LightSpeed Pong - Python")
            font = pygame.font.Font(None, 40)
            small = pygame.font.Font(None, 19)
            clock = pygame.time.Clock()

        beginning = previous = time.monotonic()

        while True:
            current = time.monotonic()
            now = current - beginning
            dt = min(current - previous, 0.05)
            previous = current

            if not test:
                if any(
                    event.type == pygame.QUIT
                    for event in pygame.event.get()
                ):
                    break

            if port:
                lines, pending = read_lines(port, pending)

                for line in lines:
                    kind, data = parse_report(line)

                    if (
                        kind == "READY"
                        and data == (args.role, args.rate)
                        and not ready
                    ):
                        ready, started = True, now
                        print("ESP32 ready.")

                        if test and args.role == "B":
                            print(
                                "Waiting for A. "
                                "Ctrl+C stops this program."
                            )

                    elif kind == "R" and ready:
                        last_receive = now
                        if not test:
                            decode(s, data, args.role)

                    elif kind == "STAT":
                        stats = data

                if not ready and now - last_config >= 3:
                    send(
                        port,
                        f"C {args.role} {args.rate} {int(test)}\n",
                    )
                    last_config = now

                if not ready and now > 12:
                    print(
                        "No firmware reply. Upload the ESP32 "
                        "code from the C++ version."
                    )
                    break

            linked = args.role == "L" or (
                ready
                and now - last_receive < 1 + 600 / args.rate
            )

            if not test:
                update(
                    s, dt, args.role, linked,
                    pygame.key.get_pressed(),
                    pygame.key.get_focused(),
                )

            # Send the current state every 100 milliseconds.
            if port and ready and now - last_data >= 0.1:
                if test:
                    data = [
                        (pattern * 17 + i * 43) & 255
                        for i in range(5)
                    ]
                    pattern += 1
                else:
                    data = encode(s, args.role, linked)

                send(port, "D " + " ".join(map(str, data)) + "\n")
                last_data = now

            failed = (
                100 * (stats["sent"] - stats["received"])
                / stats["sent"]
                if stats["sent"] else 0
            )

            if test:
                if (
                    args.role == "A"
                    and ready
                    and now - last_print >= 1
                ):
                    if stats["received"]:
                        print(
                            f'sent={stats["sent"]} '
                            f'returned={stats["received"]} '
                            f'failed={failed:.1f}% '
                            f'mean_RTT={stats["average"] / 1000:.2f} ms'
                        )
                    else:
                        print(
                            f'sent={stats["sent"]} returned=0 | '
                            "waiting for a valid round trip"
                        )
                    last_print = now

                if (
                    args.role == "A"
                    and started is not None
                    and now - started >= args.seconds
                ):
                    break

                time.sleep(0.002)

            else:
                if args.role == "L":
                    status = "LOCAL | W/S + arrows | R reset"
                else:
                    link_text = (
                        "LINK OK" if linked else "WAITING FOR LINK"
                    )
                    status = f"{args.role} | {link_text} | W/S"

                if args.role == "A" and stats["received"]:
                    status += (
                        f' | RTT {stats["average"] / 1000:.1f} ms'
                        f' | failed {failed:.1f}% | R reset'
                    )

                draw(screen, font, small, s, status)
                clock.tick(60)

    except KeyboardInterrupt:
        print("Stopped.")

    except (serial.SerialException, OSError) as error:
        print(f"Error: {error}")
        print("Check the COM port and close other programs using it.")

    finally:
        if port and port.is_open:
            try:
                send(port, "X\n")
                time.sleep(0.03)
            except (serial.SerialException, OSError):
                pass
            port.close()

        pygame.quit()

        if args.role == "A":
            try:
                save_results(stats, args.rate, args.mode)
            except OSError as error:
                print(f"Could not save results: {error}")


if __name__ == "__main__":
    main()
