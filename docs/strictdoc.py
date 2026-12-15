from strictdoc.api.config import ProjectConfig, SourceTree

config = ProjectConfig(
    project_title="CORA_BLE",
    dir_for_sdoc_assets="docs",
    source_trees=[
        SourceTree(source_dir="src"),
        SourceTree(source_dir="tests"),
    ]
)