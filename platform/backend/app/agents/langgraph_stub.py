from dataclasses import dataclass


@dataclass
class NodeResult:
    node: str
    output: str


def run_supervisor_cycle(goal: str) -> list[NodeResult]:
    return [
        NodeResult(node='Supervisor', output=f'accepted:{goal}'),
        NodeResult(node='Planner', output='milestones-created'),
        NodeResult(node='Coding', output='tasks-generated'),
        NodeResult(node='Validation', output='checks-scheduled'),
    ]
