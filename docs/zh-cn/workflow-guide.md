# 各环节的执行流程汇总

## compconfigservice工作流程更新流程

### compconfigservice整体工作总流程

![compconfigservice整体工作总流程](./figures/workflow-self-total-simple.png)

### compconfigservice单包更新流程

![compconfigservice单包更新流程](./figures/workflow-self-updateBundle-simple.png)

### compconfigservice系统配置更新流程

![compconfigservice系统配置更新流程](./figures/workflow-self-StartUp-simple.png)


## 下游调用方的典型调用时机

### 用户开机启动时调用

![用户开机启动时调用](./figures/workflow-startup.png)

### 用户触发特定应用行为时调用

![用户触发特定应用行为时调用](./figures/workflow-special-act.png)