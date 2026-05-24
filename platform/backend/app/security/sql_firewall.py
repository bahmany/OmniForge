import re
from app.schemas.models import SqlValidation

DENY = re.compile(r"\b(delete|truncate|drop|alter|update|insert|merge|grant|revoke)\b", re.I)
ALLOW = re.compile(r"^\s*(select|with|explain)\b", re.I)


def validate_sql(sql: str) -> SqlValidation:
    if DENY.search(sql):
        return SqlValidation(False, "Destructive or mutating SQL blocked", 95, True, "mutating")
    if not ALLOW.search(sql):
        return SqlValidation(False, "Only SELECT/WITH/EXPLAIN allowed by default", 85, True, "unknown")
    if re.search(r"\bjoin\b", sql, re.I):
        return SqlValidation(True, "Read-only query allowed (complex)", 25, False, "read_only_complex")
    return SqlValidation(True, "Read-only query allowed", 10, False, "read_only")
