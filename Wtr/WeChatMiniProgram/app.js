// 气象站微信小程序 - 主应用文件
App({
  onLaunch() {
    console.log('气象站小程序启动')
    
    // 初始化全局数据
    this.globalData = {
      isBluetoothConnected: false,
      deviceId: '',
      serviceId: '',
      characteristicId: '',
      weatherData: {
        temperature: 0,
        humidity: 0,
        updateTime: new Date()
      },
      dataHistory: []
    }
    
    // 检查蓝牙适配器状态
    this.checkBluetoothState()
  },

  onShow() {
    console.log('小程序显示')
  },

  onHide() {
    console.log('小程序隐藏')
  },

  onError(error) {
    console.error('小程序发生错误:', error)
  },

  /**
   * 检查蓝牙适配器状态
   */
  checkBluetoothState() {
    wx.getBluetoothAdapterState({
      success: (res) => {
        console.log('蓝牙适配器状态:', res)
        if (!res.available) {
          wx.showToast({
            title: '请开启蓝牙',
            icon: 'none'
          })
        }
      },
      fail: (error) => {
        console.error('获取蓝牙状态失败:', error)
      }
    })
  },

  /**
   * 全局数据
   */
  globalData: {}
})