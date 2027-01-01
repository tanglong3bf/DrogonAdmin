import { mock } from './adapter'

// mock
import './auth'
import './dept'
import './user'
import './user_center'
import './role'
import './module'
import './menu'

// 放行未mock的接口
mock.onAny().passThrough()
