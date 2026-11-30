## VBO（Vertex Buffer Object）：顶点数据的仓库
是 GPU 显存中的一块缓冲区，专门用来存储顶点的原始属性数据，比如位置坐标、颜色、法线等
## EBO/IBO（Element Buffer Object / Index Buffer Object）：
存顶点在 VBO 中的编号（索引）。它规定了 OpenGL 按照什么顺序去读取 VBO 里的顶点来构成三角形
- 为什么需要它？（解决重复顶点问题）
如果你想画一个正方形（两个三角形），如果不使用 EBO，你需要定义 6 个顶点（因为两个三角形需要 6 个点），但正方形实际上只有 4 个角，这就造成了数据冗余
## VAO（Vertex Array Object）：顶点数组对象
是一个 OpenGL 容器对象，用于存储所有与顶点数据配置相关的状态
VAO 是一个"配置快照"，它记住了所有 glVertexAttribPointer 的调用和 glEnableVertexAttribArray 的设置，让你不用每次都重新配置。
没有 VAO 时每次绘制都需要重新配置，使用 VAO 后初始化时配置一次，绘制时只需绑定 VAO即可
![](./1.png)
## VAO vs VBO vs EBO
|对象|	全称|	存储内容|	作用|
|:---:|:---:|:---:|:---:|
|VAO|	Vertex Array Object	|配置状态|	记录属性配置和 EBO 绑定|
|VBO|	Vertex Buffer Object|	顶点数据|	存储顶点位置、颜色等|
|EBO|	Element Buffer Object|	索引数据|	存储顶点索引|
