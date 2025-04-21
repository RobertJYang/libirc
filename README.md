# libirc

Integrated-remote-console client libraries

# windows部署环境
## 1、编译需要visual studio + cmake + openssl + boost源码（也可以使用预编译版组织目录）

### 1.1 例子使用的环境visual studio2022 + boost_1_87_0 + cmake 4.0.1 + openssl 3.5.0

``
    部署完环境，按照实际的路径修改配置config.ini；
    将boost源码解压到.\boost_src目录，确保解压后目录存在.\boost_src\bootstrap.bat；
    然后执行build.bat即可；
    测试工具的可执行文件在bin目录里面；
    我们提供的API会以静态库形式，在libs目录下生成。
``

## 2、本API开发说明

```
    src目录存放的是API的所有代码
    test目录存放的是API的测试代码，按照模块区分
```
