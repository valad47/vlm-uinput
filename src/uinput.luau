local uinput = {}
      uinput.LOAD_SO = true
      uinput.SO_PREFIX = "vlm_"

function uinput.create_device() end
function uinput.send_key() end
function uinput.destroy_device() end

return uinput