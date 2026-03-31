# 最新消息

## 已支持按名字存取petri网
json格式如下，其中title已可读写，timestamp可读，parameters基本没问题。description和keyword还不能读写
```
{
    "title": "俊哥petri",   //前端显示
    "description": "根据俊哥的petri画的图",
    "keyword": "固定位置",
    "timestamp": 1637811406604,  // 前端显示
    "places": [		// 库所集合
	{
            "id": "s1",
            "cx": 100,
            "cy": 150,
            "mark": 0
        }
    ],
    "transitions": [	// 变迁集合
	{
            "id": "ts1",
            "cx": 200,
            "cy": 150
        }
    ],
    "links": [		// 有向弧集合
	{
            "from": "s1~",
            "to": "ts1-",
            "index": 0,
            "isEnabled_transition": true
        }
    ],
    "fixed_positions": [ 	// 固定位置的库所和变迁
	{
            "id": "s1-",
            "x": 1,
            "y": 3
        }
    ],
    "parameters": {		// petri网的部分参数
        "托肯速度": 2000,
        "行间距": 150,
        "列间距": 100,
        "translate": "translate(40.409696654117084,1.0756527042192516) scale(0.757858283255199)"  // 控制平移和缩放
    }
}
```

# 安装与运行

### 安装一个服务器环境（以npm上发布的live-server为例）
要运行这个项目的代码，需要起一个本地服务器。如果不知道如何开启一个服务器，可以运行项目中附带的
node-v16.11.1-x64.msi , 或者到
```
https://nodejs.org/zh-cn/
```
下载一个适用的版本

下载完后，打开cmd，输入
```
npm i -g live-server
```

npm是node的一个包管理器，在安装node时会自动进行安装。它使用户免于到网上搜索再下载一些程序包，只要是发布到npm的包都能简单地通过
```
npm i 程序包名
```
进行安装。npm将自动帮助搜索适合当前系统和运行环境版本的程序包。刚才安装的是live-server, -g参数表示全局安装，而非安装到当前文件夹里。npm加上了-g安装的程序，都能在新开的cmd窗口里直接调用。

之所以要新开一个cmd窗口，是因为旧的cmd窗口加载的是旧的环境变量。而新安装的程序添加的新的环境变量，在旧的窗口里找不到，会显示"xxx 不是内部或外部命令，也不是可运行的程序或批处理文件。"

综上所述，在新开的cmd窗口中，cd到这个d3showPN的项目文件夹里，假设在C:\Users\Administrator\d3showPN，即输入
```
cd C:\Users\Administrator\d3showPN
```
然后输入
```
live-server
```
如无意外，即可启动一个本地的服务器。

使用vscode作为开发环境时，也可以通过安装插件 live-server，然后在编辑区右键菜单启动相应服务器

### 定义自己的petri网

代码系统的输入是json文件，定义了库所、变迁和弧长，以及延时。

项目中的json文件是配置文件，提交时将被忽略（在.gitignore中配置），以避免各自的petri网互相覆盖

项目中的所有.json.template文件，首次运行这个代码时，需要将它们重命名为.json，才可以正常看到示例的petri网。可以手动重命名，也可以代码修改

具体地说，可以在当前路径下的cmd中，运行如下重命名代码：
```
ren link.json.template link.json
ren places.json.template places.json
ren transitions.json.template transitions.json
```
即可运行示例的petri网

如要画自己的petri网，只需要把库所、变迁和弧的对应关系，在相应的json文件里按照原来的格式填入即可。如有问题欢迎随时垂询。通过反馈的问题，我们也可以更加优化代码的可读性

### 通过浏览器访问已启动的服务器

本地的服务器有很多个名字，localhost，127.0.0.1，或者当前的局域网ip，都可以指向本地。在上述步骤中，live-server的控制台输出里，可以看到"Available on" 下面跟着若干个个地址，实际上都是同一个地址。现在只需打开浏览器，随便选一个地址粘贴进去，例如访问
```
localhost:8080
```
即可看到项目的网页。

因为http默认约定，不加任何后缀的话，默认访问项目中的index.html文件。如果项目里有一个index.html文件，则不需要进一步输入
```
localhost:8080/index.html
```
就能访问。但是，如果项目文件夹里有另一个html文件需要访问，比如说叫app.html。那么，如果要访问这个文件，就必须输入 
```
localhost:8080/app.html
```

此外，localhost:8080这个地址，冒号前面表示ip地址，ip地址应该是形如10.4.7.4这个样子。而localhost比较特殊，他是给本地ip地址：127.0.0.1起的一个别名。冒号后面表示端口号。

### 注意事项
开发js要与浏览器打交道，特别注意浏览器为了加速浏览，会有一个缓存机制。在一定时间内，访问它，只会访问到缓存的版本。这导致开发的时候，更改的代码的效果不能够实时反映到浏览器里，系统失去了能控性。所以，要在控制台禁用缓存。

第二项注意，就是在index.html里引入js文件时，要注意先后顺序。基础包，例如jquery.js, d3.js，要放在<b>最前面</b>，自己的代码的引入要放后面

# 项目结构说明
```
index.html   # 浏览器执行的入口，在这个文件里面又链接到许多个js文件
favicon.ico  # 标签页的图标，随便找的
d3.min.js  # d3js的引用包
findHotSpot.js # 寻找热点节点
jquery.js  # jquery的引用包
buttonBindFunctions.js   # 大部分按钮相关的函数
tools.js   # json定义的petri网在d3js上的实现
websocketRelated.js  # websocket 相关(即与C++通信部分代码)
readme.md	# 说明
node-v16.11.1-x64.msi # node安装包

# 项目中提供三个.json.template文件，需要重命名为.json
# 重命名后的3个json文件为各自的配置文件，提交时.gitignore将忽略以避免各自的petri网互相覆盖
links.json.template    # 弧的关系集，示例文件
places.json.template 	# 库所的集合，示例文件
transitions.json.template # 变迁的集合，示例文件
Delays.json.template # 延时的集合，示例文件

findHotSpot.py 	# 寻找热点库所的python程序 # 已移除
nodeToFreeze.json # 这个是python程序自动生成的 # 已移除
```

# 利用git查看这个项目的历史版本
可用的命令如：
```
git log # 查看commitID（提交id）和commit message（提交日志）
git log -p in.html # 查看某个文件的详细更改记录
git log -p tools.js
git log --stat  # 查看每个提交都有哪些文件做了更改

git checkout [commitID（前4位以上）]  # 可以切换代码版本，查看运行效果
git checkout master # 切回主分支
```
