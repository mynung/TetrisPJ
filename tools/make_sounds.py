"""효과음 12개를 직접 합성해서 assets/sound/에 WAV로 만든다.

외부 음원을 쓰지 않으므로 저작권 걱정이 없다 (보고서: "효과음은 팀이 직접 합성").
게임은 Windows PlaySound(winmm)로 이 파일들을 재생한다.

실행 (프로젝트 폴더에서):  python3 tools/make_sounds.py
형식: 22,050Hz, 16비트, 모노 PCM
"""
import math
import os
import random
import struct
import wave

RATE = 22050
OUT_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets", "sound")


def tone(freq, ms, volume=0.5, shape="square", end_freq=None):
    """freq에서 end_freq로 미끄러지는 음 하나. 끝을 부드럽게 줄여 '틱' 잡음을 없앤다."""
    count = int(RATE * ms / 1000)
    end_freq = end_freq or freq
    samples = []
    phase = 0.0
    for i in range(count):
        t = i / count
        f = freq + (end_freq - freq) * t
        phase += f / RATE
        p = phase % 1.0
        if shape == "square":
            value = 1.0 if p < 0.5 else -1.0
        elif shape == "triangle":
            value = 4 * abs(p - 0.5) - 1
        else:
            value = math.sin(2 * math.pi * p)
        attack = min(1.0, i / (RATE * 0.004))          # 4ms 동안 켜짐
        release = min(1.0, (count - i) / (RATE * 0.02))  # 마지막 20ms 동안 꺼짐
        samples.append(value * volume * attack * release)
    return samples


def noise(ms, volume=0.5, decay=6.0):
    rng = random.Random(7)  # 같은 소리가 나오도록 씨앗 고정
    count = int(RATE * ms / 1000)
    return [rng.uniform(-1, 1) * volume * math.exp(-decay * i / count) for i in range(count)]


def silence(ms):
    return [0.0] * int(RATE * ms / 1000)


def mix(a, b):
    length = max(len(a), len(b))
    a = a + [0.0] * (length - len(a))
    b = b + [0.0] * (length - len(b))
    return [x + y for x, y in zip(a, b)]


def melody(notes, shape="square", volume=0.4):
    out = []
    for freq, ms in notes:
        out += tone(freq, ms, volume, shape) if freq else silence(ms)
    return out


C5, D5, E5, G5, A5, C6, E6 = 523, 587, 659, 784, 880, 1047, 1319
SOUNDS = {
    "select.wav": tone(880, 50, 0.3),                                         # 선택
    "lock.wav": mix(tone(160, 70, 0.5, "triangle", 90), noise(40, 0.2, 10)),  # 고정: 쿵
    "clear.wav": melody([(C5, 50), (E5, 50), (G5, 90)], "square", 0.35),      # 출고
    "break.wav": mix(noise(260, 0.6, 5), tone(120, 200, 0.3, "square", 60)),  # 파손: 와장창
    "bonus.wav": melody([(988, 70), (E6, 160)], "square", 0.3),               # 보너스: 띠링
    "stage_clear.wav": melody([(C5, 120), (E5, 120), (G5, 120), (C6, 380)], "square", 0.35),  # 클리어
    "stage_fail.wav": melody([(392, 160), (330, 160), (262, 160), (196, 420)], "triangle", 0.5),  # 실패
    "speedup.wav": tone(300, 320, 0.3, "square", 900),                       # 가속: 위로 미끄러짐
    "supervisor.wav": melody([(1200, 90), (1500, 90), (1200, 90), (1500, 150)], "sine", 0.45),  # 반장: 호루라기
    "tick.wav": tone(1000, 35, 0.35),                                         # 경고: 째깍
    "dialog.wav": tone(660, 35, 0.2, "triangle"),                            # 대사
    "ending.wav": melody([(C5, 180), (E5, 180), (G5, 180), (E5, 180), (G5, 180), (C6, 600)], "triangle", 0.5),  # 엔딩
}


def write(name, samples):
    path = os.path.join(OUT_DIR, name)
    with wave.open(path, "wb") as f:
        f.setnchannels(1)
        f.setsampwidth(2)
        f.setframerate(RATE)
        frames = b"".join(struct.pack("<h", int(max(-1.0, min(1.0, s)) * 32767)) for s in samples)
        f.writeframes(frames)
    print(f"{name:18s} {len(samples) * 1000 // RATE:5d} ms")


if __name__ == "__main__":
    os.makedirs(OUT_DIR, exist_ok=True)
    for file_name, data in SOUNDS.items():
        write(file_name, data)
