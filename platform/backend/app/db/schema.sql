create table if not exists audit_events (
  id bigserial primary key,
  kind text not null,
  detail text not null,
  created_at timestamptz not null default now()
);

create table if not exists approvals (
  id bigserial primary key,
  action text not null,
  risk_score int not null,
  status text not null default 'pending',
  created_at timestamptz not null default now()
);
