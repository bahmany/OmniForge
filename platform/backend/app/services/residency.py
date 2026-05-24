class ModelResidencyManager:
    def __init__(self, primary_model: str):
        self.primary_model = primary_model
        self._loaded = {primary_model}

    def pin_adapter(self, adapter_name: str) -> None:
        self._loaded.add(f"adapter:{adapter_name}")

    def loaded_models(self) -> list[str]:
        return sorted(self._loaded)
