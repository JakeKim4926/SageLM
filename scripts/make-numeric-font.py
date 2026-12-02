"""SageLM Numeric 생성: Pretendard에 tnum(고정폭 숫자)을 굳히고 이름을 바꾼다.

필요: pip install opentype-feature-freezer (fonttools 포함)
사용: python scripts/make-numeric-font.py
결과: SageLM/resources/SageLMNumeric{Regular,SemiBold,Bold}.ttf

「Pretendard」는 OFL 예약 서체명이라 파생 서체 이름에 쓸 수 없다 (resources/PretendardLicense.txt).
이름 ID 1·3·4·6·16만 바꾸고 저작권 표기(ID 0)와 라이선스(ID 13·14)는 그대로 둔다.
"""
import os
import subprocess
import sys
import tempfile

from fontTools.ttLib import TTFont

RESOURCES = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "SageLM", "resources")
FONTS = [("PretendardRegular.ttf", "SageLMNumericRegular.ttf"),
         ("PretendardSemiBold.ttf", "SageLMNumericSemiBold.ttf"),
         ("PretendardBold.ttf", "SageLMNumericBold.ttf")]
OLD_NAME = "Pretendard"
NEW_FAMILY = "SageLM Numeric"
NEW_POSTSCRIPT = "SageLMNumeric"
RENAMED_NAME_IDS = (1, 3, 4, 6, 16, 18, 21)
POSTSCRIPT_NAME_ID = 6
DIGITS = "0123456789"


def freeze_tabular_digits(source, target):
    subprocess.check_call([sys.executable, "-c",
                           "from opentype_feature_freezer.cli import main; main()",
                           "-f", "tnum", source, target])


def rename(font):
    for record in font["name"].names:
        if record.nameID not in RENAMED_NAME_IDS:
            continue
        text = str(record)
        if OLD_NAME not in text:
            continue
        replacement = NEW_POSTSCRIPT if record.nameID == POSTSCRIPT_NAME_ID else NEW_FAMILY
        record.string = text.replace(OLD_NAME, replacement)


def digit_widths(font):
    cmap = font.getBestCmap()
    return {font["hmtx"][cmap[ord(c)]][0] for c in DIGITS}


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    with tempfile.TemporaryDirectory() as work:
        for source_name, target_name in FONTS:
            frozen = os.path.join(work, target_name)
            freeze_tabular_digits(os.path.join(RESOURCES, source_name), frozen)
            font = TTFont(frozen)
            rename(font)
            widths = digit_widths(font)
            if len(widths) != 1:
                raise SystemExit("%s: 숫자 폭이 하나가 아니다 %s" % (target_name, sorted(widths)))
            font.save(os.path.join(RESOURCES, target_name))
            print("%s 생성 (숫자 폭 %d)" % (target_name, widths.pop()))


if __name__ == "__main__":
    main()
