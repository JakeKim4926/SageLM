"""10만 행 시험 DB 생성: 이관된 DB의 선납서(SageOrderItem)를 복제해 목표 행 수를 채운다.

사용: python scripts/make-test-ledger-db.py <이관된 sagelm.db> <만들 DB> [목표 행 수, 기본 100000]
원본 DB는 바꾸지 않는다. 복제한 행은 id만 새로 받고 나머지 열은 원본과 같다.
성능 측정(SPEC N-1·N-2)용이다. 고객에게 배포하지 않는다.
"""
import shutil
import sqlite3
import sys

DEFAULT_TARGET_ROWS = 100000
ORDER_TABLE = "SageOrderItem"


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    if len(sys.argv) < 3:
        raise SystemExit(__doc__)
    source_path, target_path = sys.argv[1], sys.argv[2]
    target_rows = int(sys.argv[3]) if len(sys.argv) > 3 else DEFAULT_TARGET_ROWS

    shutil.copyfile(source_path, target_path)
    connection = sqlite3.connect(target_path)
    columns = [row[1] for row in connection.execute("PRAGMA table_info(%s)" % ORDER_TABLE) if row[1] != "id"]
    column_list = ", ".join(columns)

    source_count = connection.execute("SELECT COUNT(*) FROM %s" % ORDER_TABLE).fetchone()[0]
    if source_count == 0:
        raise SystemExit("원본 DB에 선납서 행이 없다 — 먼저 엑셀 이관을 실행한다")

    count = source_count
    while count < target_rows:
        remaining = target_rows - count
        connection.execute(
            "INSERT INTO %s (%s) SELECT %s FROM %s WHERE id IN (SELECT id FROM %s ORDER BY id LIMIT ?)"
            % (ORDER_TABLE, column_list, column_list, ORDER_TABLE, ORDER_TABLE),
            (min(remaining, source_count),))
        count = connection.execute("SELECT COUNT(*) FROM %s" % ORDER_TABLE).fetchone()[0]
    connection.commit()
    connection.execute("VACUUM")
    connection.close()
    print("%s: 선납서 %d행 (원본 %d행)" % (target_path, count, source_count))


if __name__ == "__main__":
    main()
