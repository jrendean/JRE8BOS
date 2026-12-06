# Shared address/size syntax for reporting and strict map validation. Keep their
# different missing-artifact policies in the callers; only conversion is common.
function Convert-BuildNumber($value) {
    if ($value -match '^0x') {
        return [Convert]::ToInt32($value.Substring(2), 16)
    }
    if ($value -match '^\$') {
        return [Convert]::ToInt32($value.Substring(1), 16)
    }
    return [Convert]::ToInt32($value, 10)
}
