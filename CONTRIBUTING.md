# Contributing / 贡献指南

1. Create a focused branch and describe the user-visible or algorithmic change. / 创建聚焦的分支，并说明界面或算法变化。
2. Build with CMake on at least one supported platform. / 至少在一个支持平台完成 CMake 构建。
3. Run `python3 -m py_compile download_dataset.py` when changing the dataset helper. / 修改数据集脚本后执行该语法检查。
4. Update bilingual documentation when behavior, model requirements, data paths, or privacy implications change. / 行为、模型要求、数据路径或隐私影响变化时同步更新双语文档。
5. Do not commit model binaries, datasets, embeddings, labels, generated builds, or personal images. / 不得提交模型二进制、数据集、特征、标签、构建产物或个人图像。

For algorithm changes, report the dataset split, sample counts, evaluation metric, threshold, random seed (if applicable), and limitations. Avoid unsupported accuracy claims. / 算法改动需说明数据划分、样本量、评价指标、阈值、随机种子（如适用）和局限，不得给出无依据的准确率声明。
