from dataclasses import dataclass


@dataclass
class AgentState:
    goal: str
    active_agent: str = "Supervisor"
    status: str = "running"


def run_hierarchical_plan(goal: str) -> AgentState:
    # placeholder for LangGraph StateGraph integration
    return AgentState(goal=goal, active_agent="Planner", status="planned")
