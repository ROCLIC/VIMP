// ROCLIC
type CounterState = { count: number }
const initial: CounterState = { count: 0 }
const nextCount = (state: CounterState): CounterState => ({ count: state.count + 1 })
const formatCount = (state: CounterState): string => "VIMP · " + state.count

// ROCLIC
const mount = document.querySelector<HTMLElement>("#counter")
if (mount && mount.dataset.variant === "plain") {
    let state = initial
    const button = document.createElement("button")
    button.textContent = formatCount(state)
    button.onclick = () => {
        state = nextCount(state)
        button.textContent = formatCount(state)
    }
    mount.appendChild(button)
}
// ROCLIC
