<template>
	<view class="container">
		<view class="status-bar-placeholder"></view>

		<!-- 顶部标题栏 -->
		<view class="header-section">
			<view class="title-wrapper">
				<text class="app-title">智能宠物终端</text>
				<view class="title-dot"></view>
			</view>
			<view class="device-tag">
				<view class="status-dot" :class="{ 'pulse': isPolling }"></view>
				<text class="tag-text">{{ isPolling ? '在线监测中' : '监测已暂停' }}</text>
			</view>
		</view>

		<!-- 核心状态：余粮展示 -->
		<view class="main-card food-card">
			<view class="card-header">
				<text class="card-title">余粮数量</text>
				<switch :checked="isPolling" @change="togglePolling" color="#FF9800" style="transform:scale(0.6)"/>
			</view>
			<view class="food-display">
				<text class="food-value">{{ properties.height ?? '--' }}</text>
				<text class="food-unit">g</text>
			</view>
			<view class="update-info">
				<text class="update-time">最后同步: {{ cloudUpdateTime }}</text>
			</view>
		</view>

		<!-- 环境状态 -->
		<view class="info-grid">
			<view class="grid-item card">
				<text class="grid-label">环境温度</text>
				<view class="grid-value-box">
					<text class="grid-value">{{ properties.temp ?? '--' }}</text>
					<text class="grid-unit">℃</text>
				</view>
			</view>
			<view class="grid-item card">
				<text class="grid-label">环境湿度</text>
				<view class="grid-value-box">
					<text class="grid-value">{{ properties.humi ?? '--' }}</text>
					<text class="grid-unit">%</text>
				</view>
			</view>
		</view>

		<!-- 宠物动态监测 -->
		<view class="section-title">动态感知</view>
		<view class="card status-row">
			<view class="status-item">
				<text class="status-label">宠物动态</text>
				<view class="status-badge" :class="{ 'active': properties.pir }">
					<text class="badge-text">{{ properties.pir ? '捕捉到活动' : '当前安静' }}</text>
				</view>
			</view>
			<view class="status-divider"></view>
			<view class="status-item">
				<text class="status-label">食盆感应</text>
				<view class="status-badge" :class="{ 'active': properties.prox }">
					<text class="badge-text">{{ properties.prox ? '宠物就餐中' : '食盆空置' }}</text>
				</view>
			</view>
		</view>

		<!-- 快捷操作 -->
		<view class="section-title">快捷操作</view>
		<view class="card action-card">
			<view class="action-info">
				<text class="action-title">手动加餐</text>
				<text class="action-desc">立即为爱宠投喂一份健康宠粮</text>
			</view>
			<button class="feed-btn" @click="feedNow">立即投喂</button>
		</view>

		<!-- 投喂时间设置 -->
		<view class="section-title">定时投喂管理</view>
		<view class="card schedule-card">
			<view class="schedule-info-row">
				<view class="info-item">
					<text class="action-title">当前设定</text>
					<text class="current-time-val">{{ properties.feed_hour !== null ? properties.feed_hour + ':00' : '未设置' }}</text>
				</view>
				<view class="status-divider-v"></view>
				<view class="info-item">
					<text class="action-title">新设定值</text>
					<text class="action-desc">范围 0-23h</text>
				</view>
			</view>
			
			<view class="schedule-form">
				<input
					class="time-input"
					type="number"
					v-model="feedHourInput"
					placeholder="输入小时 (0-23)"
					@focus="onInputFocus"
					@blur="onInputBlur"
				/>
				<button class="feed-btn schedule-btn" @click="setFeedHour">保存设置</button>
			</view>
		</view>

		<view class="card log-card">
			<view class="log-content">
				<text class="log-icon">记录</text>
				<text class="log-text">{{ properties.record || '暂无近期投喂记录' }}</text>
			</view>
		</view>
	</view>
</template>

<script>
	import { getOneNetToken } from '../../utils/onenet_token.js';

	export default {
		data() {
			return {
				productId: 'cRYuMEVk34',
				deviceName: 'pet',
				accessKey: 'Rdkz3YeXH7Xz5YvX7cNP5Xu3WWWXD5Eh3Vkrc/eLD/M=' ,
				
				properties: {
					height: null,     
					humi: null,       
					pir: false,       
					prox: false,      
					temp: null,       
					record: '',
					feed_hour: null
				},
				
				isPolling: true,
				timer: null,
				cloudUpdateTime: '尚未获取',
				feedHourInput: ''
			}
		},
		onLoad() {
			this.startPolling();
		},
		onUnload() {
			this.stopPolling();
		},
		methods: {
			togglePolling(e) {
				this.isPolling = e.detail.value;
				if (this.isPolling) {
					this.startPolling();
				} else {
					this.stopPolling();
				}
			},
			startPolling() {
				this.fetchData();
				if (this.timer) clearInterval(this.timer);
				this.timer = setInterval(() => {
					this.fetchData();
				}, 1000); 
			},
			stopPolling() {
				if (this.timer) {
					clearInterval(this.timer);
					this.timer = null;
				}
			},
			fetchData() {
				try {
					const token = getOneNetToken(this.productId, this.deviceName, this.accessKey);
					uni.request({
						url: 'https://iot-api.heclouds.com/thingmodel/query-device-property',
						method: 'GET',
						data: {
							product_id: this.productId,
							device_name: this.deviceName
						},
						header: { 'Authorization': token },
						success: (res) => {
							if (res.data.code === 0) {
								const dataArr = res.data.data;
								if (Array.isArray(dataArr) && dataArr.length > 0) {
									const firstTime = dataArr[0].time;
									if (firstTime) {
										const d = new Date(firstTime);
										this.cloudUpdateTime = `${d.getHours().toString().padStart(2, '0')}:${d.getMinutes().toString().padStart(2, '0')}:${d.getSeconds().toString().padStart(2, '0')}`;
									}

									dataArr.forEach(item => {
										const key = item.identifier || item.id;
										if (this.properties.hasOwnProperty(key)) {
											let val = item.value;
											if (['pir', 'prox'].includes(key)) {
												val = (val === 1 || val === true || val === 'true');
											} else if (['height', 'temp', 'humi', 'feed_hour'].includes(key)) {
												val = parseFloat(val);
											}
											this.$set(this.properties, key, val);
										}
									});
								}
							}
						}
					});
				} catch (e) {
					console.error('Fetch Error:', e);
				}
			},
			onInputFocus() {},
			onInputBlur() {},
			feedNow() {
				const token = getOneNetToken(this.productId, this.deviceName, this.accessKey);
				uni.showLoading({ title: '指令下发中...', mask: true });
				
				uni.request({
					url: 'https://iot-api.heclouds.com/thingmodel/set-device-property',
					method: 'POST',
					header: { 
						'Authorization': token, 
						'Content-Type': 'application/json' 
					},
					data: { 
						product_id: this.productId, 
						device_name: this.deviceName, 
						params: { "motor_flag": true } 
					},
					success: (res) => {
						uni.hideLoading();
						if (res.data.code === 0) {
							uni.showToast({ title: '投喂指令已送达', icon: 'success' });
							setTimeout(() => this.fetchData(), 2000);
						} else {
							uni.showToast({ title: '下发失败: ' + res.data.msg, icon: 'none' });
						}
					},
					fail: (err) => {
						uni.hideLoading();
						uni.showToast({ title: '网络请求失败', icon: 'none' });
					}
				});
			},
			setFeedHour() {
				const feedHour = Number(this.feedHourInput);
				if (!Number.isInteger(feedHour) || feedHour < 0 || feedHour > 23) {
					uni.showToast({ title: '请输入 0-23 的整数', icon: 'none' });
					return;
				}

				const token = getOneNetToken(this.productId, this.deviceName, this.accessKey);
				uni.showLoading({ title: '保存中...', mask: true });

				uni.request({
					url: 'https://iot-api.heclouds.com/thingmodel/set-device-property',
					method: 'POST',
					header: {
						'Authorization': token,
						'Content-Type': 'application/json'
					},
					data: {
						product_id: this.productId,
						device_name: this.deviceName,
						params: { feed_hour: feedHour }
					},
					success: (res) => {
						uni.hideLoading();
						if (res.data.code === 0) {
							this.properties.feed_hour = feedHour;
							this.feedHourInput = String(feedHour);
							uni.showToast({ title: '投喂时间已保存', icon: 'success' });
							setTimeout(() => this.fetchData(), 1000);
						} else {
							uni.showToast({ title: '保存失败: ' + res.data.msg, icon: 'none' });
						}
					},
					fail: () => {
						uni.hideLoading();
						uni.showToast({ title: '网络请求失败', icon: 'none' });
					}
				});
			}
		}
	}
</script>

<style>
	page { 
		background-image: url('/static/BG.png'); 
		background-size: cover; 
		background-position: center; 
		background-attachment: fixed; 
	}
	
	.container { 
		display: flex; 
		flex-direction: column; 
		padding: 0 40rpx 80rpx; 
		min-height: 100vh; 
		background: linear-gradient(to bottom, rgba(255,255,255,0.1), rgba(255,255,255,0.4));
	}
	
	.status-bar-placeholder { 
		height: var(--status-bar-height); 
		width: 100%; 
		margin-bottom: 20rpx; 
	}

	/* 椤堕儴鏍囬鏍?*/
	.header-section { 
		margin-bottom: 50rpx; 
		display: flex; 
		justify-content: space-between; 
		align-items: flex-end; 
	}
	
	.title-wrapper {
		display: flex;
		align-items: center;
	}
	
	.app-title { 
		font-size: 52rpx; 
		font-weight: 900; 
		color: #2c3e50; 
		letter-spacing: 2rpx;
	}
	
	.title-dot {
		width: 12rpx;
		height: 12rpx;
		background-color: #FF9800;
		border-radius: 50%;
		margin-left: 10rpx;
		margin-top: 20rpx;
	}

	.device-tag { 
		display: flex;
		align-items: center;
		background-color: rgba(255, 255, 255, 0.9); 
		padding: 10rpx 24rpx; 
		border-radius: 40rpx; 
		box-shadow: 0 4rpx 12rpx rgba(0,0,0,0.05);
	}
	
	.status-dot { 
		width: 14rpx; 
		height: 14rpx; 
		border-radius: 50%; 
		background-color: #d1d1d1; 
		margin-right: 12rpx; 
	}
	
	.status-dot.pulse { 
		background-color: #4CAF50; 
		animation: breathing 2s infinite; 
	}
	
	@keyframes breathing { 
		0% { transform: scale(0.8); opacity: 0.5; } 
		50% { transform: scale(1.2); opacity: 1; } 
		100% { transform: scale(0.8); opacity: 0.5; } 
	}

	.tag-text { 
		font-size: 24rpx; 
		color: #666; 
		font-weight: 600; 
	}

	/* 閫氱敤鍗＄墖鏍峰紡 */
	.card { 
		background-color: rgba(255, 255, 255, 0.88); 
		border-radius: 40rpx; 
		padding: 36rpx; 
		box-shadow: 0 16rpx 40rpx rgba(0, 0, 0, 0.04); 
		margin-bottom: 30rpx; 
		backdrop-filter: blur(20rpx); 
	}

	.section-title { 
		font-size: 30rpx; 
		font-weight: 700; 
		color: #2c3e50; 
		margin: 40rpx 0 24rpx 10rpx; 
	}

	/* 鏍稿績鍗＄墖锛氫綑绮樉绀?*/
	.main-card {
		background: linear-gradient(135deg, rgba(255,255,255,0.95), rgba(255,255,255,0.85));
		border-radius: 50rpx;
		padding: 44rpx;
		box-shadow: 0 20rpx 50rpx rgba(255, 152, 0, 0.15);
		margin-bottom: 40rpx;
		border: 1rpx solid rgba(255, 255, 255, 0.5);
	}
	
	.card-header {
		display: flex;
		justify-content: space-between;
		align-items: center;
		margin-bottom: 20rpx;
	}
	
	.card-title {
		font-size: 28rpx;
		color: #7f8c8d;
		font-weight: 600;
	}
	
	.food-display {
		display: flex;
		align-items: baseline;
		justify-content: center;
		padding: 20rpx 0;
	}
	
	.food-value {
		font-size: 110rpx;
		font-weight: 900;
		color: #FF9800;
		line-height: 1;
	}
	
	.food-unit {
		font-size: 36rpx;
		color: #FF9800;
		font-weight: 600;
		margin-left: 10rpx;
	}
	
	.update-info {
		display: flex;
		justify-content: center;
		margin-top: 10rpx;
	}
	
	.update-time {
		font-size: 22rpx;
		color: #bdc3c7;
	}

	/* 缃戞牸淇℃伅 */
	.info-grid {
		display: flex;
		gap: 30rpx;
		margin-bottom: 10rpx;
	}
	
	.grid-item {
		flex: 1;
		display: flex;
		flex-direction: column;
		align-items: center;
		padding: 30rpx !important;
	}
	
	.grid-label {
		font-size: 24rpx;
		color: #95a5a6;
		margin-bottom: 16rpx;
	}
	
	.grid-value-box {
		display: flex;
		align-items: baseline;
	}
	
	.grid-value {
		font-size: 44rpx;
		font-weight: 800;
		color: #2c3e50;
	}
	
	.grid-unit {
		font-size: 22rpx;
		color: #95a5a6;
		margin-left: 6rpx;
		font-weight: 600;
	}

	/* 鐘舵€佽 */
	.status-row {
		display: flex;
		justify-content: space-between;
		align-items: center;
		padding: 40rpx !important;
	}
	
	.status-item {
		flex: 1;
		display: flex;
		flex-direction: column;
		align-items: center;
	}
	
	.status-divider {
		width: 2rpx;
		height: 60rpx;
		background-color: rgba(0,0,0,0.05);
	}
	
	.status-label {
		font-size: 26rpx;
		color: #7f8c8d;
		margin-bottom: 16rpx;
	}
	
	.status-badge {
		background-color: #f0f3f5;
		padding: 8rpx 24rpx;
		border-radius: 100rpx;
		transition: all 0.3s;
	}
	
	.status-badge.active {
		background-color: #e8f5e9;
	}
	
	.badge-text {
		font-size: 24rpx;
		color: #95a5a6;
		font-weight: 600;
	}
	
	.status-badge.active .badge-text {
		color: #4CAF50;
	}

	/* 鎿嶄綔鍗＄墖 */
	.action-card {
		display: flex;
		justify-content: space-between;
		align-items: center;
		padding: 40rpx !important;
		background: linear-gradient(to right, rgba(255,255,255,0.9), rgba(255,248,225,0.9));
	}
	
	.action-info {
		display: flex;
		flex-direction: column;
	}
	
	.action-title {
		font-size: 32rpx;
		font-weight: 800;
		color: #2c3e50;
	}
	
	.action-desc {
		font-size: 22rpx;
		color: #95a5a6;
		margin-top: 8rpx;
	}
	
	.feed-btn {
		margin: 0;
		min-width: 180rpx;
		height: 84rpx;
		line-height: 84rpx;
		font-size: 28rpx;
		border-radius: 42rpx;
		background: linear-gradient(135deg, #FF9800, #F57C00);
		color: #fff;
		font-weight: 700;
		box-shadow: 0 10rpx 20rpx rgba(255, 152, 0, 0.2);
		border: none;
	}
	
	.feed-btn:active {
		transform: scale(0.95);
		opacity: 0.9;
	}

	.schedule-card {
		padding: 40rpx !important;
		background: linear-gradient(to right, rgba(255,255,255,0.9), rgba(255,243,224,0.92));
	}

	.schedule-form {
		display: flex;
		align-items: center;
		gap: 20rpx;
		margin-top: 28rpx;
	}

	.time-input {
		flex: 1;
		height: 84rpx;
		padding: 0 28rpx;
		background-color: rgba(255, 255, 255, 0.96);
		border: 2rpx solid rgba(255, 152, 0, 0.2);
		border-radius: 24rpx;
		box-sizing: border-box;
		font-size: 28rpx;
		color: #2c3e50;
	}

	.time-input-placeholder {
		color: #b0b8c1;
	}

	.schedule-btn {
		min-width: 140rpx;
	}

	/* 鏃ュ織鍗＄墖 */
	.log-card {
		padding: 30rpx 40rpx !important;
	}
	
	.log-content {
		display: flex;
		align-items: flex-start;
	}
	
	.log-icon {
		font-size: 32rpx;
		margin-right: 20rpx;
	}
	
	.log-text {
		font-size: 26rpx;
		color: #5d6d7e;
		line-height: 1.6;
		flex: 1;
	}
</style>
