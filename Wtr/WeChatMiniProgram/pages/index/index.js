// =====================================================
// 大学生物联网入门项目：微信小程序端（精简版）
// =====================================================
// 功能：通过蓝牙BLE连接HM-10，接收Arduino发送的“温度,湿度”CSV数据并展示
// 架构：
// - 通信层（utils/bluetooth.js）：封装蓝牙适配器、设备搜索、连接、服务发现、通知监听、数据解析
// - 页面层（本文件）：仅负责页面状态管理与数据显示，调用通信层提供的方法
// 这样能让学生清晰分离“通信逻辑”和“界面逻辑”，便于理解与维护

// 统一引入蓝牙通信管理器（单例），避免多处require造成混乱
const bluetooth = require('../../utils/bluetooth.js').default || require('../../utils/bluetooth.js')

Page({
  // =====================================================
  //                    数据定义
  // =====================================================
  data: {
    // 设备连接状态
    isConnected: false,           // 是否已连接设备
    isSearching: false,           // 是否正在搜索设备
    devices: [],                  // 搜索到的设备列表
    selectedDevice: null,         // 当前连接的设备
    connectedDeviceName: '',      // 连接设备的名称

    // 温湿度数据
    weatherData: {
      temperature: 0,             // 当前温度值
      humidity: 0                 // 当前湿度值
    },
    updateTime: '',               // 最后更新时间

    // 数据接收统计
    dataStats: {
      rawData: '暂无数据',          // 最新接收的原始数据
      dataCount: 0,               // 启动以来接收的数据条数
      receiveTime: '00:00:00'     // 最新数据接收时间
    },

    // 状态信息
    statusMessage: '等待连接设备...',  // 状态提示信息
  },

  // =====================================================
  //                  页面生命周期
  // =====================================================
  onLoad() {
    console.log('气象站小程序启动')
    this.initializeBluetooth()
  },

  onShow() {
    console.log('页面显示')
    // 现在是自动持续接收数据，不需要手动刷新
  },

  onUnload() {
    console.log('页面卸载，清理蓝牙连接')
    this.cleanup()
  },

  // =====================================================
  //                  蓝牙初始化
  // =====================================================
  /**
   * 初始化蓝牙适配器
   * 功能说明：
   * 1. 开启蓝牙适配器
   * 2. 检查蓝牙状态
   * 3. 为后续连接做准备
   */
  initializeBluetooth() {
    // 交由工具模块初始化蓝牙适配器，页面只负责展示状态
    bluetooth.init()
      .then((res) => {
        console.log('✅ 蓝牙适配器初始化成功', res)
        this.setData({ statusMessage: '蓝牙已准备就绪，可以搜索设备' })
      })
      .catch((error) => {
        console.error('❌ 蓝牙适配器初始化失败', error)
        this.setData({ statusMessage: '请检查手机蓝牙是否开启' })
        wx.showModal({ title: '蓝牙未开启', content: '请开启手机蓝牙后重试', showCancel: false })
      })
  },

  // =====================================================
  //                  设备搜索连接
  // =====================================================
  /**
   * 搜索气象站设备
   * 功能说明：
   * 1. 开始搜索蓝牙设备
   * 2. 过滤出气象站相关设备
   * 3. 显示可连接设备列表
   */
  searchDevices() {
    this.setData({
      isSearching: true,
      statusMessage: '正在搜索气象站设备...',
      devices: []
    })

    // 如果已连接，则把当前连接设备优先加入列表，避免“已连接设备不广播导致找不到”的困惑
    const initialDevices = []
    if (this.data.isConnected && this.data.selectedDevice) {
      initialDevices.push(this.data.selectedDevice)
    }

    bluetooth.searchDevices(10000)
      .then((list) => {
        // 合并：已连接设备 + 扫描到的设备（按deviceId去重）
        const merged = [...initialDevices]
        for (const d of list) {
          if (!merged.some(x => x.deviceId === d.deviceId)) {
            merged.push(d)
          }
        }
        this.setData({ devices: merged, statusMessage: `搜索完成，找到${merged.length}个气象站设备` })
      })
      .catch((error) => {
        console.error('❌ 搜索蓝牙设备失败', error)
        this.setData({ statusMessage: '搜索设备失败，请重试' })
        wx.showToast({ title: '搜索失败', icon: 'none' })
      })
      .finally(() => {
        this.setData({ isSearching: false })
      })
  },

  // 设备发现、过滤、停止搜索均已迁移到通信层，这里不再保留页面级函数

  /**
   * 选择并连接设备
   * 参数：e - 点击事件，包含设备信息
   */
  selectDevice(e) {
    const device = e.currentTarget.dataset.device
    console.log('用户选择设备:', device.name)
    
    this.connectToWeatherStation(device)
  },

  // =====================================================
  //                  设备连接管理
  // =====================================================
  /**
   * 连接到气象站设备
   * 功能说明：
   * 1. 建立BLE连接
   * 2. 发现数据传输服务和特征值
   * 3. 启用数据接收
   */
  async connectToWeatherStation(device) {
    this.setData({
      isConnecting: true,
      statusMessage: '正在连接气象站...'
    })

    try {
      try { wx.stopBluetoothDevicesDiscovery() } catch (e) {}
      await bluetooth.connect(device.deviceId)

      this.setData({
        isConnected: true,
        selectedDevice: device,
        connectedDeviceName: device.name,
        statusMessage: '设备连接成功，正在设置数据接收...'
      })

      // 模块内已完成通知启用，这里注册数据回调，保持页面展示逻辑不变
      bluetooth.setDataCallback((weatherData, rawString) => {
        try {
          this.updateDataStats(rawString)
          this.updateWeatherDisplay(weatherData)
          this.setData({ statusMessage: `数据更新: ${weatherData.temperature}°C, ${weatherData.humidity}%` })
        } catch (e) {
          console.error('页面数据更新失败', e)
        }
      })

    } catch (error) {
      console.error('❌ 连接设备失败:', error)
      this.setData({
        statusMessage: `连接失败: ${error.errMsg || error.message}`
      })
      wx.showToast({
        title: '连接失败',
        icon: 'none'
      })
    } finally {
      this.setData({
        isConnecting: false
      })
    }
  },

  // 数据解析已在通信层完成，这里专注于统计与显示

  /**
   * 更新数据统计信息
   * 功能说明：记录原始数据、数据条数、接收时间
   */
  updateDataStats(rawDataString) {
    const currentCount = this.data.dataStats.dataCount + 1
    const receiveTime = this.formatTime(new Date())
    
    console.log(`📊 数据统计 - 第${currentCount}条: ${rawDataString}`)
    
    this.setData({
      dataStats: {
        rawData: rawDataString,
        dataCount: currentCount,
        receiveTime: receiveTime
      }
    })
  },

  /**
   * 更新天气数据显示
   */
  updateWeatherDisplay(weatherData) {
    console.log('更新界面显示:', weatherData)
    
    this.setData({
      weatherData: {
        temperature: weatherData.temperature,
        humidity: weatherData.humidity
      },
      updateTime: this.formatTime(weatherData.updateTime)
    })
  },

  /**
   * 格式化时间显示
   */
  formatTime(date) {
    const hours = date.getHours().toString().padStart(2, '0')
    const minutes = date.getMinutes().toString().padStart(2, '0')
    const seconds = date.getSeconds().toString().padStart(2, '0')
    return `${hours}:${minutes}:${seconds}`
  },

  // =====================================================
  //                  连接管理
  // =====================================================
  /**
   * 断开设备连接
   */
  disconnectDevice() {
    if (this.data.selectedDevice) {
      bluetooth.disconnect()
    }

    this.cleanup()
    
    this.setData({
      isConnected: false,
      selectedDevice: null,
      connectedDeviceName: '',
      weatherData: {
        temperature: 0,
        humidity: 0
      },
      updateTime: '',
      dataStats: {
        rawData: '暂无数据',
        dataCount: 0,
        receiveTime: '00:00:00'
      },
      statusMessage: '已断开连接'
    })
    
    wx.showToast({
      title: '已断开连接',
      icon: 'none'
    })
  },

  /**
   * 清理资源
   */
  cleanup() {
    // 清理定时器等资源
    if (this.dataRequestTimer) {
      clearInterval(this.dataRequestTimer)
      this.dataRequestTimer = null
    }
    try {
      // 页面清理：断开连接与解绑监听，但不关闭蓝牙适配器
      bluetooth.disconnect()
      try { wx.offBluetoothDeviceFound() } catch (e) {}
      try { wx.offBLECharacteristicValueChange() } catch (e) {}
    } catch (e) {}
  }
})