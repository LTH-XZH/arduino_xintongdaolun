/**
 * 蓝牙工具类（HM-10 BLE 专用）
 * 统一管理：适配器初始化、设备搜索、连接、服务/特征发现、通知监听、数据解析
 * 数据格式：温度,湿度 （例如："25.2,60.0"）
 */

class BluetoothManager {
  constructor() {
    this.isConnected = false
    this.deviceId = ''
    this.serviceId = ''
    this.characteristicId = ''
    this.dataCallback = null
  }

  /**
   * 初始化蓝牙适配器
   */
  init() {
    return new Promise((resolve, reject) => {
      wx.openBluetoothAdapter({
        success: (res) => {
          console.log('蓝牙适配器初始化成功', res)
          resolve(res)
        },
        fail: (error) => {
          console.error('蓝牙适配器初始化失败', error)
          reject(error)
        }
      })
    })
  }

  /**
   * 搜索蓝牙设备
   */
  searchDevices(timeout = 10000) {
    return new Promise((resolve, reject) => {
      const devices = []

      // 为兼容部分机型：确保适配器开启；失败也继续尝试扫描
      const startScanCore = () => {
        try { wx.offBluetoothDeviceFound() } catch (e) {}
        try { wx.stopBluetoothDevicesDiscovery() } catch (e) {}

        // 给系统一点时间复位（断开后广告需要恢复）
        setTimeout(() => {
          wx.startBluetoothDevicesDiscovery({
            // 使用allowDuplicatesKey=true以便收到多次广播，部分设备名字在后续广播的localName中出现
            allowDuplicatesKey: true,
            success: (res) => {
              console.log('开始搜索设备', res)

              // 监听设备发现
              wx.onBluetoothDeviceFound((res) => {
                res.devices.forEach(device => {
                  if (this.isWeatherStationDevice(device)) {
                    if (!devices.some(d => d.deviceId === device.deviceId)) {
                      devices.push(device)
                    }
                  }
                })
              })

              // 超时停止搜索
              setTimeout(() => {
                wx.stopBluetoothDevicesDiscovery()
                // 移除监听，避免遗留
                wx.offBluetoothDeviceFound()
                resolve(devices)
              }, timeout)
            },
            fail: (error) => {
              console.error('搜索设备失败', error)
              reject(error)
            }
          })
        }, 300)
      }

      try {
        wx.openBluetoothAdapter({
          success: () => startScanCore(),
          fail: () => startScanCore()
        })
      } catch (e) {
        startScanCore()
      }
    })
  }

  /**
   * 判断是否为气象站设备
   */
  isWeatherStationDevice(device) {
    // 有些平台在扫描初期只提供localName
    const name = (device.name || device.localName || '').toLowerCase()
    const keywords = ['hm-10', 'hm10', 'hmsoft', 'sensordata', 'weatherstation']
    return keywords.some(k => name.includes(k))
  }

  /**
   * 连接设备
   */
  connect(deviceId) {
    return new Promise((resolve, reject) => {
      // 建议：连接前确保已停止扫描（由页面调用），此处直接连接
      wx.createBLEConnection({
        deviceId,
        success: async (res) => {
          try {
            console.log('连接成功', res)
            this.deviceId = deviceId
            this.isConnected = true

            // 发现服务与特征：优先 FFE1，其次任意可通知特征
            const ok = await this.discoverDataChannel(deviceId)
            if (!ok) {
              throw new Error('未找到可用数据通道（FFE1或可通知特征）')
            }
            resolve(res)
          } catch (e) {
            reject(e)
          }
        },
        fail: (error) => {
          console.error('连接失败', error)
          reject(error)
        }
      })
    })
  }

  /**
   * 获取设备服务
   */
  async discoverDataChannel(deviceId) {
    const servicesRes = await wx.getBLEDeviceServices({ deviceId })
    console.log('获取到服务数量:', servicesRes.services.length)

    // 优先匹配 FFE1
    for (const service of servicesRes.services) {
      const charsRes = await wx.getBLEDeviceCharacteristics({
        deviceId,
        serviceId: service.uuid
      })
      for (const ch of charsRes.characteristics) {
        const isFFE1 = (ch.uuid || '').toLowerCase().includes('ffe1')
        if (isFFE1) {
          console.log('✅ 找到HM-10数据特征值:', ch.uuid)
          await this.enableNotification(deviceId, service.uuid, ch.uuid)
          this.serviceId = service.uuid
          this.characteristicId = ch.uuid
          return true
        }
      }
    }

    // 回退：找任意可通知的特征
    for (const service of servicesRes.services) {
      const charsRes = await wx.getBLEDeviceCharacteristics({
        deviceId,
        serviceId: service.uuid
      })
      for (const ch of charsRes.characteristics) {
        if (ch.properties && ch.properties.notify) {
          console.log('使用可通知特征值:', ch.uuid)
          await this.enableNotification(deviceId, service.uuid, ch.uuid)
          this.serviceId = service.uuid
          this.characteristicId = ch.uuid
          return true
        }
      }
    }

    return false
  }

  // （已移除旧的getCharacteristics实现，改为discoverDataChannel统一处理）

  /**
   * 启用通知
   */
  enableNotification(deviceId, serviceId, characteristicId) {
    return new Promise((resolve, reject) => {
      wx.notifyBLECharacteristicValueChange({
        deviceId: deviceId,
        serviceId: serviceId,
        characteristicId: characteristicId,
        state: true,
        success: (res) => {
          console.log('启用通知成功', res)
          
          // 避免重复监听：先解绑再绑定
          try { wx.offBLECharacteristicValueChange() } catch (e) {}
          wx.onBLECharacteristicValueChange(this.onDataReceived.bind(this))
          resolve()
        },
        fail: (error) => {
          console.error('启用通知失败', error)
          reject(error)
        }
      })
    })
  }

  /**
   * 数据接收处理
   */
  onDataReceived(res) {
    console.log('接收到数据', res)
    
    try {
      // 将ArrayBuffer转换为字符串
      const data = this.arrayBufferToString(res.value)
      console.log('解析数据:', data)
      
      // 跳过设备信息类广播（名称等）
      const deviceInfoKeywords = ['SensorData', 'WeatherStation', 'HMSoft', 'HM-10']
      if (deviceInfoKeywords.some(k => data.includes(k))) {
        return
      }

      // 解析气象站CSV数据（温度,湿度）
      const weatherData = this.parseCsvTemperatureHumidity(data)
      
      if (weatherData && this.dataCallback) {
        this.dataCallback(weatherData, data)
      }
    } catch (error) {
      console.error('数据解析失败', error)
    }
  }

  /**
   * ArrayBuffer转字符串
   */
  arrayBufferToString(buffer) {
    const uint8Array = new Uint8Array(buffer)
    let str = ''
    for (let i = 0; i < uint8Array.length; i++) {
      str += String.fromCharCode(uint8Array[i])
    }
    return str
  }

  /**
   * 解析气象站数据
   * 数据格式：START,温度,湿度,时间戳,END
   */
  parseCsvTemperatureHumidity(dataString) {
    try {
      if (!dataString || !dataString.includes(',')) return null
      const parts = dataString.trim().split(',')
      if (parts.length < 2) return null

      const temperature = parseFloat(parts[0])
      const humidity = parseFloat(parts[1])
      if (isNaN(temperature) || isNaN(humidity)) return null
      if (temperature < -40 || temperature > 80 || humidity < 0 || humidity > 100) return null

      return {
        temperature,
        humidity,
        timestamp: Date.now(),
        updateTime: new Date()
      }
    } catch (error) {
      console.error('数据格式解析错误', error)
      return null
    }
  }

  /**
   * 断开连接
   */
  disconnect() {
    if (this.deviceId) {
      wx.closeBLEConnection({
        deviceId: this.deviceId,
        success: (res) => {
          console.log('断开连接成功', res)
        },
        fail: (error) => {
          console.error('断开连接失败', error)
        }
      })
    }
    
    this.reset()
  }

  /**
   * 重置状态
   */
  reset() {
    this.isConnected = false
    this.deviceId = ''
    this.serviceId = ''
    this.characteristicId = ''
    this.dataCallback = null
  }

  /**
   * 设置数据回调
   */
  setDataCallback(callback) {
    this.dataCallback = callback
  }

  /**
   * 清理资源
   */
  cleanup() {
    try { this.disconnect() } catch (e) {}
    try { wx.offBluetoothDeviceFound() } catch (e) {}
    try { wx.offBLECharacteristicValueChange() } catch (e) {}
    // 注意：不在常规清理中关闭蓝牙适配器，避免二次搜索失败
  }
}

// 导出单例
const bluetoothManager = new BluetoothManager()
export default bluetoothManager