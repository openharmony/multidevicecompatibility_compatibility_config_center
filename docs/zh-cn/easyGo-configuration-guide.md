# easyGo配置说明

> 注意：当前easyGo配置仅供应用开发者使用，禁止开发者自行修改easyGo的配置规范，不可以在easy_go.json增加超出easyGo的配置规范范围的配置字段名或修改/删除easyGo的配置规范范围内的配置字段名

## 配置内容说明

easy_go.json是一个标准的Object类型JSON文件，整体结构分为两层。第一层配置设备类型；第二层配置对应设备类型下的显示模式。

一个基本的easy_go.json配置示例如下：

```json
{
  "common": {
    "displayModeOptions": {
      "wideWindowMode": "navigationSplit",
      "squareWindowMode": "navigationSplit",
      "navigationSplitOptions": {
        "homePage": "navBar",
        "relatedPage": "CategoryPage",
        "mode": 0
      }
    }
  }
}
```

### 支持鼠标输入事件

配置鼠标左键、轴事件或右键转换为触摸/长按事件。

#### 配置鼠标左键或轴事件转触摸

通过配置easy_go.json第二层multiModalInputOptions字段，将对应设备类型下的鼠标左键事件、轴事件转换成触摸事件发送给应用，从而达到类似手机上点击和滑动的效果。

在PC/2in1设备上，配置为鼠标左键事件不转换成触摸事件，示例如下。

```json
{
  "common": {},
  "2in1": {
      "multiModalInputOptions": {
         "mouse2TouchEventMode": "disabled"
      }
  }
}
```

第一层的2in1表示在PC/2in1类型的设备上鼠标左键事件或轴事件可转换成触摸事件。2in1第二层的multiModalInputOptions字段，用来设置事件输入选项。内部字段说明如下。

|字段名|类型|说明|可选|
|:-------------------|:-----|:---------------|:-|
|mouse2TouchEventMode|string|配置鼠标左键事件转触摸事件模式。|是|

mouse2TouchEventMode可配置字段说明。

|枚举值|说明|
|:---------------------|:-----------------------------------|
|"all"|表示鼠标左键事件全部都转换成触摸事件。|
|"xcomponentAndWebOnly"|表示鼠标左键事件在XComponent和Web组件里需要转换成触摸事件。|
|"disabled"|表示鼠标左键事件全部都不转换成触摸事件。|

#### 配置鼠标右键转长按

从API版本26.0.1开始，支持contextMenuOptions字段。通过配置easy_go.json第二层contextMenuOptions字段，可以将对应设备类型下的鼠标右键事件转换成长按事件发送给应用，从而达到类似手机上手指长按的效果。

在PC/2in1设备上，配置所有ArkUI组件的鼠标右键事件转换成长按事件，示例如下。

```json
{
  "common": {},
  "2in1": {
    "contextMenuOptions": {
      "rightMouse2LongPress": true,
      "needTransferComponent": ["All"]
    }
  }
}
```

第一层的2in1表示在PC/2in1类型的设备上鼠标右键可转换成长按事件。2in1第二层的contextMenuOptions字段，用来配置鼠标右键转换长按事件生效规则。因为只有PC/2in1设备和tablet设备支持右键转长按，所以common和phone的第二层不可配置contextMenuOptions字段。contextMenuOptions内部字段说明如下。

|字段名|类型|说明|可选|
|:--------------------|:-------|:------------------------------------------------------------------------------------------------------------------------------------------------------|:-|
|rightMouse2LongPress|boolean|是否启用右键转长按策略。取值范围：true表示启用右键转长按策略，右键点击事件将被转换为长按事件；false表示不启用，右键点击事件将按系统默认行为处理。当取值为false时，needTransferComponent配置不生效。|否|
|needTransferComponent|string[]|指定生效组件列表，决定哪些组件上的右键事件会被转换为长按事件。数组可为空，为空时表示不转换任何组件的右键事件。数组元素必须为下方枚举值之一。不配置时默认为空数组。needTransferComponent为空数组时，即使rightMouse2LongPress为true，也不会转换任何组件的右键事件。|是|

needTransferComponent数组中可选枚举类型说明。

|枚举值|说明|
|:------------------|:--------|
|"TextInput"|文本输入框|
|"TextArea"|多行文本输入框|
|"RichEditor"|富文本编辑器|
|"RichText"|富文本|
|"Text"|文本|
|"RenderNode"|渲染节点|
|"XComponent"|自绘制组件|
|"Image"|图片|
|"RelativeContainer"|相对布局容器|
|"All"|所有ArkUI组件|

needTransferComponent字段额外说明。

|规则|说明|
|:---------|:----------------------------------------------------------|
|全部生效|设置"needTransferComponent": ["All"]表示所有ArkUI组件均生效。|
|大小写敏感|组件名称区分大小写，必须严格按照上述列表填写，否则编译时会报错。|
|不允许重复|组件列表中不允许出现重复的组件名，否则编译时会报错。|
|All与其他组件共存|当列表中同时包含具体组件名和"All"时，具体组件名将被忽略，等价于仅配置"All"。建议仅使用"All"以简化配置。|
|合法值|列表中的值只能是上述9种组件名+"All"（共10种），填写其它值编译会报错。|

### 强制分栏

配置强制分栏的显示模式及相关参数。

#### 设备类型

一层配置，设置强制分栏在不同设备类型下的表现。

```json
{
   common: {},
   phone: {},
   tablet: {}
}
```

| 字段名 | 说明                                                                                                                       | 可选 | 字段类型           |
| :------- | :--------------------------------------------------------------------------------------------------------------------------- | :----- | :------------------- |
| common | 通用设备配置，为所有设备类型提供基础默认配置。                                                                             | 否   | displayModeOptions |
| phone  | phone类型设备上生效的配置，配置后common配置在phone类型设备上不再生效。                                                     | 是   | displayModeOptions |
| tablet | tablet类型设备上生效的配置，配置后common配置在tablet类型设备上不再生效。**说明：** 自由多窗模式下，暂不支持强制分栏。 | 是   | displayModeOptions |

#### 显示模式

二层配置displayModeOptions字段，设置强制分栏的显示模式，内部字段说明如下：

| 字段名                 | 说明                                                                                     | 可选 |
| :----------------------- | :----------------------------------------------------------------------------------------- | :----- |
| wideWindowMode         | 控制应用在比直板机宽的长方形宽屏窗口（>= 600vp，宽/高 > 1.2）上的显示方式。              | 否   |
| squareWindowMode       | 控制应用在比直板机宽的方形宽屏窗口（>= 600vp，高/宽 <= 1.2，宽/高 <= 1.2）上的显示方式。 | 是   |
| routerSplitOptions     | 强制分栏使用Router分栏时的配置。                                                         | 是   |
| navigationSplitOptions | 强制分栏使用Navigation分栏时的配置。                                                     | 是   |

wideWindowMode/squareWindowMode内部字段说明：

| 字段名          | 说明                                                                           |
| :---------------- | :------------------------------------------------------------------------------- |
| navigationSplit | 代表应用路由由navigation组件实现，必须配合navigationSplitOptions字段一起使用。 |
| routerSplit     | 代表应用路由由router模块实现，必须配合routerSplitOptions字段一起使用。         |
| original        | 关闭窗口显示模式的兼容运行行为。                                               |

routerSplitOptions/navigationSplitOptions内部可包含的字段说明：

| 字段名                     | 说明                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                     | 数据类型   | 可选 |
| :--------------------------- | :------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | :----------- | :----- |
| homePage                   | 主页名称，不配置时系统采用默认的策略进行主页识别。**说明：** 对于Navigation路由，如果将NavDestination作为主页，则配置为NavDestination的name；如果将Navigation首页作为主页，则配置为"navBar"。建议将Navigation实际主页配置为homePage。对于Router路由，配置为页面完整路径，由配置文件中pages列表提供，例如"pages/Index"。                                                                                                                                                                                             | 字符串     | 是   |
| relatedPage                | 关联页名称，不配置时没有关联页能力。**说明：** 内容的格式和homePage保持一致。必须有homePage才能配置relatedPage。不支持传递参数，建议配置无需动态参数的静态页面作为关联页。                                                                                                                                                                                                                                                                                                                                  | 字符串     | 是   |
| enableReducedContainerSize | 是否开启虚拟容器能力，默认值为false。- false：lpx单位、页面中横向断点、窗口宽度尺寸及屏幕宽度尺寸将使用原始尺寸进行计算。- true：lpx单位、页面中横向断点、窗口宽度尺寸及屏幕宽度尺寸均使用原始尺寸的缩小比例，按照右侧页面尺寸计算。**说明：** 开启后在强制分栏时，整个应用内生效。强制分栏退出分栏时（如：进入全屏页）自动失效。配置窗口分屏支持强制分栏时，屏幕宽度尺寸将使用原始尺寸进行计算。                                                                                                      | 布尔值     | 是   |
| fullScreenPages            | 支持全屏显示的页面数组，跳转到数组中的页面时，退出分栏显示。默认值为空数组。**说明：** 数组中每一项内容的格式和homePage保持一致，且不能和homePage、relatedPage重复。                                                                                                                                                                                                                                                                                                                                                | 字符串数组 | 是   |
| supportLandscapeFullscreen | 控制应用主动请求横屏时，页面是否全屏显示。默认值为true。- true：当应用主动请求横屏时，会退出分栏全屏显示。- false：当应用主动请求横屏时，仍然保持强制分栏效果。**说明：** 当displayModeOptions配置在2in1字段下时，不支持配置supportLandscapeFullscreen。                                                                                                                                                                                                                                                                                                                                                                   | 布尔值     | 是   |
| dialogSupportSplit         | Dialog是否支持分栏显示，默认值为true。- false：弹窗居中显示。- true：弹窗在右半屏显示。                                                                                                                                                                                                                                                                                                                                                                                                                                  | 布尔值     | 是   |
| wideSplit                  | 比直板机宽的长方形窗口（>= 600vp，宽/高>1.2）上的配置参数，包含字段：ratio、isDraggable。从API版本26.0.0开始，支持该标签。                                                                                                                                                                                                                                                                                                                                                                                               | 对象       | 是   |
| squareSplit                | 比直板机宽的方形窗口（>= 600vp，高/宽 <= 1.2，宽/高 <= 1.2）上的配置参数，包含字段：ratio、isDraggable。从API版本26.0.0开始，支持该标签。                                                                                                                                                                                                                                                                                                                                                                                | 对象       | 是   |
| mode                       | 路由模式，类型为非空整数，默认值为1。- 0：购物模式。- 1：导航模式。从API版本26.0.0开始，支持该标签。                                                                                                                                                                                                                                                                                                                                                                                                                     | 数值       | 是   |
| pagePairs                  | 配置页面跳转关系对，仅在导航模式下生效。数组中的每个对象是一个{from, to} 跳转关系对，用于配置从from页面跳转到to页面时触发分栏（from页面在左，to页面在右）。从API版本26.0.0开始，支持该标签。                                                                                                                                                                                                                                                                                                                             | 对象数组   | 是   |
| transPages                 | 过渡页面，在购物模式下生效，配置此标签的页面将固定在右侧显示，不支持右推左。默认值为空数组。**说明：** NavDestination类型为NavDestinationMode.DIALOG（可参考[NavDestinationMode枚举说明](https://gitee.com/openharmony/docs/blob/master/zh-cn/application-dev/reference/apis-arkui/arkui-ts/ts-basic-components-navdestination.md#navdestinationmode%E6%9E%9A%E4%B8%BE%E8%AF%B4%E6%98%8E11)）的页面，默认属于过渡页面。数组中每一项内容的格式和homePage保持一致，且不能和homePage、relatedPage、fullScreenPages重复。从API版本26.0.0开始，支持该标签。 | 字符串数组 | 是   |
| splitDividerColor          | 分割线颜色，支持配置深浅色模式，包含可选字段：light和dark。从API版本26.0.0开始，支持该标签。                                                                                                                                                                                                                                                                                                                                                                                                                             | 对象       | 是   |
| drawableRectHook           | [WindowProperties](https://gitee.com/openharmony/docs/blob/master/zh-cn/application-dev/reference/apis-arkui/arkts-apis-window-i.md#windowproperties).drawableRect是否开启页面级容器能力，默认值为false- false：Window.drawableRect将使用原始尺寸进行计算。- true：Window.drawableRect将使用原始尺寸的缩小比例，按照右侧页面尺寸计算。从API版本26.0.0开始，支持该标签。                                                                                                                                                                            | 布尔值     | 是   |
| enableInSplitScreen        | 是否支持在窗口分屏场景进入强制分栏，默认值为false。- false：分屏时始终不进入强制分栏。- true：分屏时窗口宽高若满足条件则进入强制分栏。从API版本26.0.0开始，支持该标签。                                                                                                                                                                                                                                                                                                                                                  | 布尔值     | 是   |

navigationSplitOptions中可额外包含如下几个字段：

| 字段名             | 说明                                                                                                                                                                                                                                                                               | 数据类型 | 可选 |
| :------------------- | :----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | :--------- | :----- |
| homeNavigationId   | 分栏Navigation的[id](https://gitee.com/openharmony/docs/blob/master/zh-cn/application-dev/reference/apis-arkui/arkui-ts/ts-universal-attributes-component-id.md#id)（组件通用属性），不配置时使用最外层Navigation进行分栏。推荐开发者配置为做全局路由的Navigation的id，如果配置为其他Navigation，可能会导致布局异常。 | 字符串   | 是   |
| disablePlaceholder | 是否隐藏占位页，默认值为false。- false：不隐藏占位页。- true：隐藏占位页。                                                                                                                                                                                                         | 布尔值   | 是   |
| disableDivider     | 是否隐藏分割线，默认值为false。- false：不隐藏分割线。- true：隐藏分割线。分割线隐藏后，splitDividerColor字段失效，不显示分割线颜色；isDraggable字段失效，分割线不可拖拽。                                                                                                         | 布尔值   | 是   |

wideSplit/squareSplit内部字段说明：

| 字段名      | 说明                                                                                                                                                                                                                 | 数据类型 | 可选 |
| :------------ | :--------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | :--------- | :----- |
| ratio       | 左右页面比例，数据格式为"正整数 \| 正整数"，范围限制在1:2到2:1之间，未配置时默认为1:1，配置超出范围时默认为范围边界值。从API版本26.0.0开始，支持该标签。                                                                  | 字符串   | 是   |
| isDraggable | 是否开启分栏拖拽功能，默认值为false。- false：不开启分栏拖拽功能。- true：开启分栏拖拽功能。开启后ratio字段失效，默认分栏比例为1:1，使用三档吸附，在1:2、1:1和2:1之间可以进行拖动。从API版本26.0.0开始，支持该标签。 | 布尔值   | 是   |

pagePairs内部可以包含多对from和to字段，两个字段必须成对出现：

| 字段名 | 说明                                                                                                      | 数据类型 | 可选 |
| :------- | :---------------------------------------------------------------------------------------------------------- | :--------- | :----- |
| from   | 触发分栏显示的源页面，格式和homePage保持一致。从API版本26.0.0开始，支持该标签。                           | 字符串   | 否   |
| to     | 触发分栏显示的目的页面，格式和homePage保持一致，配置为"*"表示任意页面。从API版本26.0.0开始，支持该标签。 | 字符串   | 否   |

splitDividerColor内部字段说明：

| 字段名 | 说明                                                                                   | 数据类型 | 可选 |
| :------- | :--------------------------------------------------------------------------------------- | :--------- | :----- |
| light  | 浅色模式颜色，类型为十六进制字符串，格式为#AARRGGBB。从API版本26.0.0开始，支持该标签。 | 字符串   | 是   |
| dark   | 深色模式颜色，类型为十六进制字符串，格式为#AARRGGBB。从API版本26.0.0开始，支持该标签。 | 字符串   | 是   |

> 说明
>
> * routerSplitOptions和navigationSplitOptions不能同时存在。开启强制分栏后，混用Router和Navigation会导致部分行为异常，因此不建议在启用强制分栏的应用中混用两种路由框架。
> * 分割线颜色默认支持深浅色模式。如果应用不适配深色模式，需要配置light和dark为相同颜色。

#### 配置示例

1. Router路由下，为通用设备配置强制分栏效果。

   * 通过common为通用设备配置强制分栏效果。
   * 将wideWindowMode及squareWindowMode字段设置为"routerSplit"，代表应用路由由Router模块实现。
   * 配置routerSplitOptions字段，按需设置主页、关联页、全屏页等字段。

```json
{
  "common": {
    "displayModeOptions": {
      "wideWindowMode": "routerSplit",
      "squareWindowMode": "routerSplit",
      "routerSplitOptions": {
        "homePage": "pages/Index",
        "relatedPage": "pages/CategoryPage",
        "fullScreenPages": [
          "pages/FullScreenImagePage"
        ],
        "supportLandscapeFullscreen": true,
        "enableReducedContainerSize": true
      }
    }
  }
}
```

2. Navigation路由下，为通用设备配置强制分栏效果。

   * 通过common为通用设备配置强制分栏效果。
   * 将wideWindowMode及squareWindowMode字段设置为"navigationSplit"，代表应用路由由Navigation组件实现。
   * 配置navigationSplitOptions字段，按需设置主页、关联页、全屏页、路由模式等字段。在平板/三折叠等长方形窗口下设置左右屏幕比例为1:2，在双折叠等方形窗口下设置左右屏幕比例为1:1。

```json
{
  "common": {
    "displayModeOptions": {
      "wideWindowMode": "navigationSplit",
      "squareWindowMode": "navigationSplit",
      "navigationSplitOptions": {
        "homePage": "navBar",
        "relatedPage": "CategoryPage",
        "fullScreenPages": [
          "FullScreenImagePage"
        ],
        "supportLandscapeFullscreen": true,
        "enableReducedContainerSize": true,
        "wideSplit": {
          "ratio": "1 | 2"
        },
        "squareSplit": {
          "ratio": "1 | 1"
        },
        "mode": 0,
        "splitDividerColor": {
          "light": "#33FFFFFF",
          "dark": "#33000000"
        },
        "drawableRectHook": true,
        "enableInSplitScreen": true
      }
    }
  }
}
```

3. 以Navigation路由为例，为tablet设备单独关闭强制分栏效果。

   * 增加tablet设备配置。
   * 将wideWindowMode、squareWindowMode字段设置为"original"，关闭窗口显示模式的兼容运行行为。

```json
{
  "common": {
    "displayModeOptions": {
      "wideWindowMode": "navigationSplit",
      "squareWindowMode": "navigationSplit",
      "navigationSplitOptions": {
        "homePage": "CategoryPage",
        "fullScreenPages": [
          "FullScreenImagePage"
        ],
        "supportLandscapeFullscreen": true,
        "enableReducedContainerSize": false
      }
    }
  },
  "tablet": {
    "displayModeOptions": {
      "wideWindowMode": "original",
      "squareWindowMode": "original"
    }
  }
}
```

## 典型开发场景

本章以鼠标输入事件及Navigation路由实现的购物类应用为载体，介绍鼠标输入的三个典型场景和强制分栏适配开发中的七个典型场景，并讲解如何通过easy_go.json配置文件进行配置。

### 支持鼠标输入事件

介绍鼠标移动、按键、滚轮的典型处理场景。

#### 处理鼠标移动

鼠标事件通过[onMouse](https://gitee.com/openharmony/docs/blob/master/zh-cn/application-dev/reference/apis-arkui/arkui-ts/ts-universal-mouse-key.md#onmouse)接口注册一个回调来接收，当鼠标事件发生时，会按照鼠标光标所在位置下的组件进行派发，派发过程同样遵循事件冒泡机制。

##### onMouse

```ts
onMouse(event: (event?: MouseEvent) => void)
```

鼠标事件回调。每当鼠标指针在绑定该API的组件内产生行为（MouseAction）时，触发事件回调，参数为[MouseEvent](https://gitee.com/openharmony/docs/blob/master/zh-cn/application-dev/reference/apis-arkui/arkui-ts/ts-universal-mouse-key.md#mouseevent对象说明)对象，表示触发此次的鼠标事件。该事件支持自定义冒泡设置，默认父子冒泡。常用于开发者自定义的鼠标行为逻辑处理。

开发者可以通过回调中的MouseEvent对象获取触发事件的坐标（displayX/displayY/windowX/windowY/x/y）、按键（[MouseButton](https://gitee.com/openharmony/docs/blob/master/zh-cn/application-dev/reference/apis-arkui/arkui-ts/ts-appendix-enums.md#mousebutton8)）、行为（[MouseAction](https://gitee.com/openharmony/docs/blob/master/zh-cn/application-dev/reference/apis-arkui/arkui-ts/ts-appendix-enums.md#mouseaction8)）、时间戳（[BaseEvent](https://gitee.com/openharmony/docs/blob/master/zh-cn/application-dev/reference/apis-arkui/arkui-ts/ts-gesture-customize-judge.md#baseevent8)的timestamp属性）、交互组件的区域（[EventTarget](https://gitee.com/openharmony/docs/blob/master/zh-cn/application-dev/reference/apis-arkui/arkui-ts/ts-universal-events-click.md#eventtarget8)）、事件来源（[SourceType](https://gitee.com/openharmony/docs/blob/master/zh-cn/application-dev/reference/apis-arkui/arkui-ts/ts-gesture-settings.md#sourcetype枚举说明8)）等。MouseEvent的回调函数stopPropagation用于设置当前事件是否阻止冒泡。
> 说明
>
> 按键（MouseButton）的值：Left/Right/Middle/Back/Forward均对应鼠标上的实体按键，当这些按键被按下或松开时触发这些按键的事件。None表示没有鼠标按键按下或松开的状态下，仅移动鼠标所触发的事件。

```TypeScript
@Entry
@Component
struct MouseMove {
  @State buttonText: string = '';
  @State columnText: string = '';
  @State text: string = 'OnMouse Sample Button';
  @State color: Color = Color.Gray;

  build() {
    Column() {
      Button(this.text, { type: ButtonType.Capsule })
        .width(200)
        .height(100)
        .backgroundColor(this.color)
        .onMouse((event?: MouseEvent) => { // 设置Button的onMouse回调
          if (event) {
            this.buttonText = 'Button onMouse:\n' + '' +
              'button = ' + event.button + '\n' +
              'action = ' + event.action + '\n' +
              'x,y = ' + '\n' + '(' + event.x + ',' + event.y + ')' + '\n' +
              'windowXY=' + '\n' + '(' + event.windowX + ',' + event.windowY + ')';
          }
        })
      Column() {
        Divider()
        Text(this.buttonText).fontColor(Color.Green).padding(5)
        Divider()
        Text(this.columnText).fontColor(Color.Red).padding(5)
      }
      .width('100%')
      .alignItems(HorizontalAlign.Start)
    }
    .width('100%')
    .height('100%')
    .justifyContent(FlexAlign.Center)
    .borderWidth(2)
    .borderColor(Color.Red)
    .onMouse((event?: MouseEvent) => { // 设置Column的onMouse回调
      if (event) {
        this.columnText = 'Column onMouse:\n' + '' +
          'button = ' + event.button + '\n' +
          'action = ' + event.action + '\n' +
          'x,y = ' + '\n' + '(' + event.x + ',' + event.y + ')' + '\n' +
          'windowXY=' + '\n' + '(' + event.windowX + ',' + event.windowY + ')';
      }
    })
  }
}
```

上面的示例中给Button绑定onMouse接口。在回调中，打印出鼠标事件的button/action等回调参数值。同时，在外层的Column容器上，也做相同的设置。整个过程可以分为以下两个动作：

1. 移动鼠标：在鼠标从Button外部移入Button内部前，仅触发了Column的onMouse回调；当鼠标移入到Button内部后，由于onMouse事件默认是冒泡的，所以此时会同时响应Column的onMouse回调和Button的onMouse回调。此过程中，由于鼠标仅有移动动作而没有点击动作，因此打印信息中的button均为0（MouseButton.None的枚举值）、action均为3（MouseAction.Move的枚举值）。

2. 点击鼠标：鼠标进入Button后进行了2次点击，分别是左键点击和右键点击。

   左键点击时：button = 1（MouseButton.Left的枚举值），按下时：action = 1（MouseAction.Press的枚举值），抬起时：action = 2（MouseAction.Release的枚举值）。

   右键点击时：button = 2（MouseButton.Right的枚举值），按下时：action = 1（MouseAction.Press的枚举值），抬起时：action = 2（MouseAction.Release的枚举值）。

![](./figures/zh-cn_image_0000002791565172.gif)

如果需要阻止鼠标事件冒泡，可以通过调用stopPropagation方法进行设置。

```TypeScript
@Entry
@Component
struct StopPropagation {
  @State buttonText: string = '';
  @State columnText: string = '';
  @State text: string = 'OnMouse Sample Button';
  @State color: Color = Color.Gray;

  build() {
    Column() {
      Button(this.text, { type: ButtonType.Capsule })
        .width(200)
        .height(100)
        .backgroundColor(this.color)
        .onMouse((event?: MouseEvent) => { // 设置Button的onMouse回调
          if (event) {
            event.stopPropagation(); // 在Button的onMouse事件中设置阻止冒泡
            this.buttonText = 'Button onMouse:\n' + '' +
              'button = ' + event.button + '\n' +
              'action = ' + event.action + '\n' +
              'x,y = ' + '\n' + '(' + event.x + ',' + event.y + ')' + '\n' +
              'windowXY=' + '\n' + '(' + event.windowX + ',' + event.windowY + ')';
          }
        })
      Column() {
        Divider()
        Text(this.buttonText).fontColor(Color.Green).padding(5)
        Divider()
        Text(this.columnText).fontColor(Color.Red).padding(5)
      }
      .width('100%')
      .alignItems(HorizontalAlign.Start)
    }
    .width('100%')
    .height('100%')
    .justifyContent(FlexAlign.Center)
    .borderWidth(2)
    .borderColor(Color.Red)
    .onMouse((event?: MouseEvent) => { // 设置Column的onMouse回调
      if (event) {
        this.columnText = 'Column onMouse:\n' + '' +
          'button = ' + event.button + '\n' +
          'action = ' + event.action + '\n' +
          'x,y = ' + '\n' + '(' + event.x + ',' + event.y + ')' + '\n' +
          'windowXY=' + '\n' + '(' + event.windowX + ',' + event.windowY + ')';
      }
    })
  }
}
```

![](./figures/zh-cn_image_0000002820525125.gif)

在子组件（Button）的onMouse中，通过回调参数event调用stopPropagation回调方法（如上）即可阻止Button子组件的鼠标事件冒泡到父组件Column上。

##### onHover

如果需要感知鼠标移入或移出控件范围，建议直接使用高级事件[onHover](https://gitee.com/openharmony/docs/blob/master/zh-cn/application-dev/reference/apis-arkui/arkui-ts/ts-universal-events-hover.md#onhover)，建议避免直接处理鼠标move事件，以保持代码简洁。

```ts
onHover(event: (isHover: boolean) => void)
```

悬浮事件回调。参数isHover类型为boolean，表示鼠标进入组件或离开组件。该事件支持自定义冒泡设置，默认父子冒泡。

若组件绑定了该接口，当鼠标指针从组件外部进入到该组件的瞬间会触发事件回调，参数isHover等于true；鼠标指针离开组件的瞬间也会触发该事件回调，参数isHover等于false。

```TypeScript
@Entry
@Component
struct OnHover {
  @State hoverText: string = 'Not Hover';
  @State color: Color = Color.Gray;

  build() {
    Column() {
      Button(this.hoverText)
        .width(200).height(100)
        .backgroundColor(this.color)
        .onHover((isHover?: boolean) => { // 使用onHover接口监听鼠标是否悬浮在Button组件上
          if (isHover) {
            this.hoverText = 'Hovered!';
            this.color = Color.Green;
          } else {
            this.hoverText = 'Not Hover';
            this.color = Color.Gray;
          }
        })
    }.width('100%').height('100%').justifyContent(FlexAlign.Center)
  }
}
```

该示例创建了一个Button组件，初始背景色为灰色，内容为"Not Hover"。示例中的Button组件绑定了onHover回调，在该回调中根据参数isHover更新组件的背景色和文本内容。

当鼠标从Button外移动到Button内的瞬间，回调响应，isHover值等于true，将组件的背景色改成Color.Green，内容变为"Hovered!"。

当鼠标从Button内移动到Button外的瞬间，回调响应，isHover值等于false，又将组件变成了初始的样式。

![](./figures/zh-cn_image_0000002820405125.gif)

#### 处理鼠标按键

当用户按下鼠标上的按键时，会产生鼠标按下事件，可以通过[MouseEvent](https://gitee.com/openharmony/docs/blob/master/zh-cn/application-dev/reference/apis-arkui/arkui-ts/ts-universal-mouse-key.md#mouseevent对象说明)访问事件的一些重要信息，如发生时间，鼠标按键（MouseButton：左键/右键等），也可以通过[getModifierKeyState](https://gitee.com/openharmony/docs/blob/master/zh-cn/application-dev/reference/apis-arkui/arkui-ts/ts-universal-events-key.md#getmodifierkeystate12)接口获取到用户在使用鼠标时，物理键盘上的**ctrl/alt/shift**这几个修饰键的按下状态，可以通过组合判断它们的状态来实现一些便捷操作。

以下是一个通过处理鼠标按键实现快速多选的示例：

```TypeScript
class ListDataSource implements IDataSource {
  private list: number[] = [];
  private listeners: DataChangeListener[] = [];

  constructor(list: number[]) {
    this.list = list;
  }

  totalCount(): number {
    return this.list.length;
  }

  getData(index: number): number {
    return this.list[index];
  }

  registerDataChangeListener(listener: DataChangeListener): void {
    if (this.listeners.indexOf(listener) < 0) {
      this.listeners.push(listener);
    }
  }

  unregisterDataChangeListener(listener: DataChangeListener): void {
    const pos = this.listeners.indexOf(listener);
    if (pos >= 0) {
      this.listeners.splice(pos, 1);
    }
  }

  // 通知控制器数据删除
  notifyDataDelete(index: number): void {
    this.listeners.forEach(listener => {
      listener.onDataDelete(index);
    });
  }

  // 在指定索引位置删除一个元素
  public deleteItem(index: number): void {
    this.list.splice(index, 1);
    this.notifyDataDelete(index);
  }
}

@Entry
@Component
struct ListExample {
  private arr: ListDataSource = new ListDataSource([0, 1, 2, 3, 4, 5, 6, 7, 8, 9]);
  private allSelectedItems: Array<number> = [];
  @State isSelected: boolean[] = [];

  @Styles
  selectedStyle(): void {
    .backgroundColor(Color.Blue);
  }

  isItemSelected(item: number): boolean {
    for (let i = 0; i < this.allSelectedItems.length; i++) {
      if (this.allSelectedItems[i] === item) {
        this.isSelected[item] = true;
        return true;
      }
    }
    this.isSelected[item] = false;
    return false;
  }

  build() {
    Column() {
      List({ space: 10, initialIndex: 0 }) {
        LazyForEach(this.arr, (index: number) => {
          ListItem() {
            Text('' + index)
              .width('100%')
              .height(100)
              .fontSize(16)
              .fontColor(this.isSelected[index] ? Color.White : Color.Black)
              .textAlign(TextAlign.Center)
          }
          .backgroundColor(Color.White)
          .selectable(true)
          .selected(this.isSelected[index])
          .stateStyles({
            selected: this.selectedStyle
          })
          .onMouse((event: MouseEvent) => {
            // 判断是否按下鼠标左键
            if (event.button === MouseButton.Left && event.action === MouseAction.Press) {
              // 判断之前是否已经是选中状态
              let isSelected: boolean = this.isItemSelected(index);
              // 判断修饰键状态
              let isCtrlPressing: boolean = false;
              if (event.getModifierKeyState) {
                try {
                  isCtrlPressing = event.getModifierKeyState(['Ctrl']);
                } catch (error) {
                  console.error('Get modifier key state failed!')
                }
              }
              // 如果没有按着ctrl键点鼠标，则强制清理掉其他选中的条目并只让当前条目选中
              if (!isCtrlPressing) {
                this.allSelectedItems = [];
                for (let i = 0; i < this.isSelected.length; i++) {
                  this.isSelected[i] = false;
                }
              }
              if (isSelected) {
                this.allSelectedItems = this.allSelectedItems.filter(item => item !== index);
                this.isSelected[index] = false;
              } else {
                this.allSelectedItems.push(index);
                this.isSelected[index] = true;
              }
            }
          })
        }, (item: string) => item)
      }
      .listDirection(Axis.Vertical)
      .scrollBar(BarState.Off)
      .friction(0.6)
      .edgeEffect(EdgeEffect.Spring)
      .width('90%')
      .height('100%')
    }
    .width('100%')
    .height('100%')
    .backgroundColor(0xDCDCDC)
    .padding({ top: 5 })
  }
}
```

![](./figures/zh-cn_image_0000002791725146.gif)

#### 处理滚轮

鼠标的滚轮是一种可以产生纵向滚动量的输入设备，当用户滚动鼠标滚轮时，系统会产生纵向[轴事件](https://gitee.com/openharmony/docs/blob/master/zh-cn/application-dev/reference/apis-arkui/arkui-ts/ts-universal-events-axis.md)上报，应用可在组件上通过[onAxisEvent](https://gitee.com/openharmony/docs/blob/master/zh-cn/application-dev/reference/apis-arkui/arkui-ts/ts-universal-events-axis.md#onaxisevent)接口接收轴事件，轴事件中上报的坐标，为鼠标光标所在的位置，而滚轮上报的角度变化可从[BaseEvent](https://gitee.com/openharmony/docs/blob/master/zh-cn/application-dev/reference/apis-arkui/arkui-ts/ts-gesture-customize-judge.md#baseevent8)的axisVertical获得。

鼠标滚轮轴事件的上报，每次都以[AxisAction](https://gitee.com/openharmony/docs/blob/master/zh-cn/application-dev/reference/apis-arkui/arkui-ts/ts-appendix-enums.md#axisaction17).BEGIN类型开始，当停止滚动时以[AxisAction](https://gitee.com/openharmony/docs/blob/master/zh-cn/application-dev/reference/apis-arkui/arkui-ts/ts-appendix-enums.md#axisaction17).END结束，慢速滚动时，会产生多段的BEGIN、END上报。当你处理axisVertical时，应确保理解它的数值含义与单位，其有以下特点：

* 上报的数值单位为角度，为单次变化量，非总量。
* 上报数值大小受系统设置中对滚轮放大倍数设置的影响。
* 系统设置中的放大倍数通过[AxisEvent](https://gitee.com/openharmony/docs/blob/master/zh-cn/application-dev/reference/apis-arkui/arkui-ts/ts-universal-events-axis.md#axisevent)中的scrollStep告知。
* 向前滚动，上报数值为负，向后滚动，上报数值为正。

如果使用滚动类组件，对于滚轮的响应，系统内部已实现，不需要额外处理。

如果使用[PanGesture](https://gitee.com/openharmony/docs/blob/master/zh-cn/application-dev/reference/apis-arkui/arkui-ts/ts-basic-gestures-pangesture.md)，对于滚轮的响应，此时向前滚动，offsetY的上报数值为正，向后滚动，offsetY的上报数值为负。
> 说明
>
> 1. 滚轮产生的纵向轴值，一般情况下只能触发纵向滚动手势，无法触发横向滚动。
> 2. 系统会在发现鼠标指针下只有能够响应横向滚动的组件时，也可以触发横向滚动。
> 3. 但只要指针下有一个可以响应纵向滚动，则会优先处理纵向，不再处理横向。

以下是纵向和横向的List响应滚轮的示例：

```TypeScript
export class ListDataSource implements IDataSource {
  private list: number[] = [];
  private listeners: DataChangeListener[] = [];

  constructor(list: number[]) {
    this.list = list;
  }

  totalCount(): number {
    return this.list.length;
  }

  getData(index: number): number {
    return this.list[index];
  }

  registerDataChangeListener(listener: DataChangeListener): void {
    if (this.listeners.indexOf(listener) < 0) {
      this.listeners.push(listener);
    }
  }

  unregisterDataChangeListener(listener: DataChangeListener): void {
    const pos = this.listeners.indexOf(listener);
    if (pos >= 0) {
      this.listeners.splice(pos, 1);
    }
  }

  // 通知控制器数据删除
  notifyDataDelete(index: number): void {
    this.listeners.forEach(listener => {
      listener.onDataDelete(index);
    });
  }

  // 通知控制器添加数据
  notifyDataAdd(index: number): void {
    this.listeners.forEach(listener => {
      listener.onDataAdd(index);
    });
  }

  // 在指定索引位置删除一个元素
  public deleteItem(index: number): void {
    this.list.splice(index, 1);
    this.notifyDataDelete(index);
  }

  // 在指定索引位置插入一个元素
  public insertItem(index: number, data: number): void {
    this.list.splice(index, 0, data);
    this.notifyDataAdd(index);
  }
}
```

```TypeScript
import { ListDataSource } from './ListDataSource';

@Entry
@Component
struct MouseWheel {
  private arr: ListDataSource = new ListDataSource([0, 1, 2, 3, 4, 5, 6, 7, 8, 9]);
  @State dir1: Axis = Axis.Vertical;

  build() {
    Column() {
      Button('Click to Change ListDirection')
        .margin(20)
        .onClick(() => {
          if (this.dir1 === Axis.Vertical) {
            this.dir1 = Axis.Horizontal;
          } else {
            this.dir1 = Axis.Vertical;
          }
        })
      List({ space: 20, initialIndex: 0 }) {
        LazyForEach(this.arr, (item: number) => {
          ListItem() {
            Text('' + item)
              .width('100%')
              .height(100)
              .fontSize(16)
              .textAlign(TextAlign.Center)
              .borderRadius(10)
              .backgroundColor(0xFFFFFF)
          }
          .margin(20)
          // 为ListItem绑定滑动手势，当在ListItem上滚动鼠标滚轮时，会优先触发ListItem的滑动手势
          .gesture(PanGesture({ direction: PanDirection.Vertical })
            .onActionStart(() => {
            })
            .onActionUpdate(() => {
            }))
        }, (item: number) => item.toString())
      }
      .borderWidth(1)
      .listDirection(this.dir1) // 排列方向
      .scrollBar(BarState.Off)
      .friction(0.6)
      .divider({
        strokeWidth: 2,
        color: 0xFFFFFF,
        startMargin: 20,
        endMargin: 20
      }) // 每行之间的分界线
      .edgeEffect(EdgeEffect.Spring) // 边缘效果设置为Spring
      .width('90%')
    }
    .width('100%')
    .height('100%')
    .backgroundColor(0xDCDCDC)
    .padding(20)
  }
}
```

![](./figures/zh-cn_image_0000002791565174.gif)

### 强制分栏

介绍强制分栏适配开发中的典型场景。

#### 配置主页与关联页

**场景描述**

默认情况下，系统会将应用的某个页面识别为主页，但是该机制在有些场景下不能准确识别主页。建议开发者主动配置主页，需要的话，还可以配置关联页。

例如在购物类应用中，开发者可以将首页设置为主页，首个商品分类页设置为启动关联页。

| 场景   | 同时配置主页和关联页                                                                                                                                                                                                                                                                            | 只配置主页                                                                                                                                                                                                                                                                                      |
| :------- | :------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | :------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| 效果图 | ![](./figures/zh-cn_image_0000002693538164.png "点击放大") | ![](./figures/zh-cn_image_0000002723217601.png "点击放大") |

**实现原理**

强制分栏提供配置主页及关联页能力。通过homePage属性设置主页，通过relatedPage属性设置关联页。

**开发步骤**

在easy_go.json配置文件中，将homePage属性设置为"navBar"，表示将Navigation首页设置为主页。将relatedPage属性设置为"CategoryPage"，表示将分类页设置为关联页。具体配置文件如下：

```json
{
  "common": {
    "displayModeOptions": {
      "wideWindowMode": "navigationSplit",
      "squareWindowMode": "navigationSplit",
      "navigationSplitOptions": {
        "homePage": "navBar",
        "relatedPage": "CategoryPage"
      }
    }
  }
}
```

#### 配置路由模式

**场景描述**

购物类应用中，用户浏览路径通常层层深入，即从商品分类进入商品列表进行筛选比较，最终进入商品详情页完成商品挑选。相比左侧主页保持不变的导航模式，在购物模式下，页面路由跳转时右侧页面始终向左推入，屏幕右侧展示路由栈栈顶页面，左侧展示路由栈次栈顶页面，更贴合“层层深入、随时回退”的浏览体验。如下图所示：

![](./figures/zh-cn_image_0000002723337523.gif "点击放大")

**实现原理**

从API版本26.0.0开始，强制分栏支持通过mode字段设置路由模式。

**开发步骤**

在easy_go.json配置文件中，将mode属性设置为0，表示将路由模式设置为购物模式。具体配置文件如下：

```json
{
  "common": {
    "displayModeOptions": {
      "wideWindowMode": "navigationSplit",
      "squareWindowMode": "navigationSplit",
      "navigationSplitOptions": {
        "homePage": "navBar",
        "relatedPage": "CategoryPage",
        "mode": 0
      }
    }
  }
}
```

#### 设置过渡页面

**场景描述**

购物模式下，页面路由跳转时右侧页面始终向左推入，屏幕右侧展示路由栈栈顶页面，左侧展示路由栈次栈顶页面。但是由于某些页面（如地址编辑页）属于临时编辑操作，将此类页面固定在右侧显示，左侧分栏内容保持不变，交互体验更连贯。如下图所示：

![](./figures/zh-cn_image_0000002693698032.gif "点击放大")

**实现原理**

从API版本26.0.0开始，强制分栏提供配置过渡页面能力。通过transPages属性设置过渡页。

**开发步骤**

在easy_go.json配置文件的transPages字段中，加入地址编辑页面。具体配置文件如下：

```json
{
  "common": {
    "displayModeOptions": {

      "navigationSplitOptions": {

        "transPages": [
          "AddressEditPage"
        ]
      }
    }
  }
}
```

#### 路由跳转过程请求全屏

**场景描述**

在商品详情页，为清晰呈现商品细节，点击商品图片后，需将图片全屏展示。如下图所示：

![](./figures/zh-cn_image_0000002693538166.gif "点击放大")

**实现原理**

强制分栏提供了全屏页能力，支持通过fullScreenPages字段指定全屏页。配置后，对应页面展示时，将暂时退出分栏模式，切换为全屏显示。页面隐藏时，恢复分栏显示。

**开发步骤**

在强制分栏配置文件的fullScreenPages字段中，加入图片浏览页。

```json
{
  "common": {
    "displayModeOptions": {
      "navigationSplitOptions": {
        "fullScreenPages": [
          "FullScreenImagePage"
        ]
      }
    }
  }
}
```

#### 路由跳转过程请求横屏显示

**场景描述**

在商品详情页中，“参数对比”、“配置表”类图片往往需要横屏展示，以解决竖屏模式下文字过小等问题。如下图所示：

![](./figures/zh-cn_image_0000002723217603.gif "点击放大")

**实现原理**

强制分栏支持通过配置supportLandscapeFullscreen字段实现横屏时全屏显示页面。在easy_go.json配置文件中配置该字段值为true后，当应用请求横屏时，会退出分栏，全屏展示页面。

**开发步骤**

在easy_go.json配置文件中，将supportLandscapeFullscreen属性设置为true，配置后，当页面申请横屏时，将退出分栏模式，切换为全屏显示。

```json
{
  "common": {
    "displayModeOptions": {
      "navigationSplitOptions": {
        "supportLandscapeFullscreen": true
      }
    }
  }
}
```

#### 开启虚拟容器能力

**场景描述**

在开启强制分栏并分栏显示时，一个窗口内部会同时显示两个页面，两个页面默认按照1:1平分窗口大小。如果页面内的元素布局使用窗口宽度，可能会导致UI元素超出页面范围被截断，开发者可以开启虚拟容器能力，此时lpx单位、页面中横向断点、窗口宽度尺寸和屏幕宽度尺寸将使用原始尺寸的一半进行计算。

**开发步骤**

在easy_go.json配置文件中，将enableReducedContainerSize属性设置为true，获取强制分栏后的断点。

```json
{
  "common": {
    "displayModeOptions": {
      "navigationSplitOptions": {
        "enableReducedContainerSize": true
      }
    }
  }
}
```

#### 强制分栏场景下触发应用内分屏

**场景描述**

在平板或三折叠三屏态（G态）等大屏设备上，当应用已进入强制分栏显示（左侧主页、右侧商品详情页）时，若用户希望在浏览商品详情的同时，打开另外的页面进行比价、查询物流等操作，可以在商品详情页顶部提供分屏入口。用户点击后以主窗口形式进入系统窗口分屏，并在分屏窗口中继续保持强制分栏效果，实现应用内的多任务体验。如下图所示：

![](./figures/zh-cn_image_0000002723337525.gif "点击放大")

**实现原理**

默认情况下，强制分栏在窗口分屏场景下不会生效。强制分栏提供enableInSplitScreen字段，配置为true后，当应用进入窗口分屏时，若分屏窗口宽高满足条件，则继续保持强制分栏显示。

**开发步骤**

1. 在easy_go.json配置文件中，将enableInSplitScreen属性设置为true。配置后，应用在窗口分屏场景下若宽高满足条件，将继续保持强制分栏效果。

```json
{
  "common": {
    "displayModeOptions": {
      "navigationSplitOptions": {
        "enableInSplitScreen": true
      }
    }
  }
}
```

2. 在商品详情页顶部添加分屏按钮。通过[isEasySplit](https://gitee.com/openharmony/docs/blob/master/zh-cn/application-dev/reference/apis-arkui/arkts-apis-uicontext-uicontext.md#iseasysplit24)()接口判断当前是否处于强制分栏态，通过[windowStatusType](https://gitee.com/openharmony/docs/blob/master/zh-cn/application-dev/reference/apis-arkui/arkts-apis-window-e.md#windowstatustype11)判断是否已处于窗口分屏，仅在分栏态且未分屏时显示按钮。

```ts
Row() {
  Image($r('app.media.ic_split_screen'))
    .width(24)
    .height(24)
}
// ...
.onClick(() => {
  this.startSplitScreen();
})
.visibility(this.mainWindowInfo.windowStatusType !== window.WindowStatusType.SPLIT_SCREEN &&
  this.getUIContext().isEasySplit() ? Visibility.Visible : Visibility.None)
```

   [GoodsDetailPage.ets](https://gitcode.com/HarmonyOS_Samples/easygo-parallel-shopping/blob/master/entry/src/main/ets/pages/GoodsDetailPage.ets#L95-L112)

3. 在按钮点击事件中，调用[startAbility](https://gitee.com/openharmony/docs/blob/master/zh-cn/application-dev/reference/apis-ability-kit/js-apis-inner-application-appServiceExtensionContext.md#startability)()接口拉起应用新的实例，并指定窗口分屏模式及主窗口占比，使应用以主窗口形式进入系统分屏。

```ts
private startSplitScreen(): void {
  try {
    const context = this.getUIContext().getHostContext() as common.UIAbilityContext;
    context.startAbility({
      bundleName: CommonConstants.BUNDLE_NAME,
      abilityName: 'EntryAbility',
    }, {
      windowMode: AbilityConstant.WindowMode.WINDOW_MODE_SPLIT_PRIMARY,
      splitRatio: window.SplitRatioPreference.PRIMARY_DOMINANT
    }).then(() => {
      hilog.info(0x0000, 'testTag', 'Succeeded in starting split screen mode.');
    }).catch((err: BusinessError) => {
      hilog.error(0x0000, 'testTag', `Failed to start split screen mode. Code: ${err.code}, message: ${err.message}`);
    });
  } catch (error) {
    let err = error as BusinessError;
    hilog.error(0x0000, 'testTag', `Failed to start split screen mode. Code: ${err.code}, message: ${err.message}`);
  }
}
```

   [GoodsDetailPage.ets](https://gitcode.com/HarmonyOS_Samples/easygo-parallel-shopping/blob/master/entry/src/main/ets/pages/GoodsDetailPage.ets#L40-L58)

## 常见问题

### UI元素超出页面范围，页面元素被截断

**问题描述**

开启强制分栏并分栏显示时，页面内的元素超出页面范围，导致被截断，如下图所示：

![](./figures/zh-cn_image_0000002693698036.png "点击放大")

**原因分析**

在开启强制分栏并分栏显示时，一个窗口内部会同时显示两个页面，两个页面默认按照1:1平分窗口大小。如果页面内的元素布局使用窗口宽度，可能会导致UI元素超出页面范围。

**解决方案**

建议采取以下策略：

1. 优先使用系统组件的自适应布局能力。
2. 开启虚拟容器能力，在强制分栏配置文件中，将enableReducedContainerSize设置为true。此时，lpx单位、页面中横向断点、窗口宽度尺寸和屏幕宽度尺寸将使用原始尺寸的一半进行计算。
3. 使用页面大小获取接口和无感监听能力：[on('navDestinationUpdate')](https://gitee.com/openharmony/docs/blob/master/zh-cn/application-dev/reference/apis-arkui/arkts-apis-uicontext-uiobserver.md#onnavdestinationupdate11)：监听[NavDestination](https://gitee.com/openharmony/docs/blob/master/zh-cn/application-dev/reference/apis-arkui/arkui-ts/ts-basic-components-navdestination.md)组件的状态变化，API 23版本及以上，返回的当前NavDestination组件状态中会包含NavDestination组件的大小。

   [on('routerPageUpdate')](https://gitee.com/openharmony/docs/blob/master/zh-cn/application-dev/reference/apis-arkui/arkts-apis-uicontext-uiobserver.md#onrouterpageupdate11)：监听Router中page页面的状态变化，API 23版本及以上，返回的当前Router页面的信息中会包含routerPage页面的大小。

   [onRouterPageSizeChange](https://gitee.com/openharmony/docs/blob/master/zh-cn/application-dev/reference/apis-arkui/arkts-apis-uicontext-uiobserver.md#onrouterpagesizechange23)()：当可见的Router页面大小发生变化时，会触发该回调函数。

   [onNavDestinationSizeChange](https://gitee.com/openharmony/docs/blob/master/zh-cn/application-dev/reference/apis-arkui/arkts-apis-uicontext-uiobserver.md#onnavdestinationsizechange23)()：当可见的NavDestination大小发生变化时，会触发该回调函数。

### 组件复用场景下，同一资源只在一个页面中显示

**问题描述**

左右两个分栏页面中，同一资源只在一个页面中显示，如下图所示：

![](./figures/zh-cn_image_0000002693538168.gif "点击放大")

**原因分析**

如果左右两个分栏页面利用ArkUI的组件复用机制共用了同一个UI资源，会导致对应的资源同一时刻只能在一个页面中显示。

**解决方案**

建议改为两边页面使用独立的UI资源，互不影响。

### 使用页面级窗口策略不生效

**问题描述**

强制分栏场景下，使用NavDestination组件提供的[preferredOrientation](https://gitee.com/openharmony/docs/blob/master/zh-cn/application-dev/reference/apis-arkui/arkui-ts/ts-basic-components-navdestination.md#preferredorientation19)属性设置页面方向时，未生效。

**原因分析**

强制分栏场景下，会同时显示左右两个页面，两个页面方向需要一致。

**解决方案**

推荐使用窗口级方案，通过window提供的[setPreferredOrientation](https://gitee.com/openharmony/docs/blob/master/zh-cn/application-dev/reference/apis-arkui/arkts-apis-window-Window.md#setpreferredorientation9)()接口设置窗口策略。

### 应用设置一镜到底等转场效果不生效

**问题描述**

强制分栏场景下，应用设置的[一镜到底](https://gitee.com/openharmony/docs/blob/master/zh-cn/design/ux-design/transition-animation.md#一镜到底)等转场效果不生效。

**原因分析**

应用接入强制分栏后，系统会屏蔽或修改部分场景动效。如：

1. Router类型的强制分栏，系统会屏蔽所有自定义转场。
2. Navigation类型的强制分栏，在主页第一次跳转到二级页面或者二级页面返回到首页时，系统会屏蔽所有转场，默认无动画跳转；购物模式场景下，系统会屏蔽自定义转场，默认右推左或左推右实现平移转场。

**解决方案**

强制分栏场景下，涉及到以上转场场景时，建议关闭自定义转场，遵循系统默认效果。

### 运行时无法仅通过配置预知强制分栏模式

**问题描述**

开发者在应用运行时需要判断当前是否处于强制分栏模式。

**原因分析**

强制分栏模式由强制分栏的配置和设备窗口形态共同决定，应用运行过程中，窗口大小变化、分屏等操作可能导致分栏模式切换，开发者无法仅通过静态配置预知运行时的分栏模式。

**解决方案**

通过UIContext提供的[isEasySplit](https://gitee.com/openharmony/docs/blob/master/zh-cn/application-dev/reference/apis-arkui/arkts-apis-uicontext-uicontext.md#iseasysplit24)()接口在运行时查询。该接口从API版本24开始支持，返回boolean类型值：true表示处于分栏模式，false表示未处于分栏模式。