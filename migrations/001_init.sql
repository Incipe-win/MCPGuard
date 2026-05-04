create table if not exists tool_call_traces (
  id bigint auto_increment primary key,
  trace_id varchar(64),
  agent_name varchar(128),
  server_name varchar(128),
  tool_name varchar(128),
  decision varchar(32),
  risk_level varchar(32),
  latency_ms int,
  created_at timestamp default current_timestamp
);

create table if not exists tool_call_events (
  id bigint auto_increment primary key,
  trace_id varchar(64),
  event_type varchar(64),
  payload_json json,
  created_at timestamp default current_timestamp
);

create table if not exists security_incidents (
  id bigint auto_increment primary key,
  trace_id varchar(64),
  incident_type varchar(64),
  severity varchar(32),
  description text,
  masked_value varchar(255),
  created_at timestamp default current_timestamp
);

create table if not exists approval_requests (
  id bigint auto_increment primary key,
  trace_id varchar(64),
  tool_name varchar(128),
  arguments_json json,
  status varchar(32),
  created_at timestamp default current_timestamp
);
