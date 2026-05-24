from app.security.sql_firewall import validate_sql


def test_allows_select():
    r = validate_sql("select * from users")
    assert r.allowed
    assert r.risk_score < 20


def test_blocks_delete():
    r = validate_sql("delete from users")
    assert not r.allowed
    assert r.requires_human_approval
