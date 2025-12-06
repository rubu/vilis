import * as React from "react"
const SvgComponent = (props) => (
  <svg
    xmlns="http://www.w3.org/2000/svg"
    xmlSpace="preserve"
    width="100%"
    height="100%"
    viewBox="0 0 256 256"
    {...props}
  >
    <g
      style={{
        stroke: "none",
        strokeWidth: 0,
        strokeDasharray: "none",
        strokeLinecap: "butt",
        strokeLinejoin: "miter",
        strokeMiterlimit: 10,
        fill: "none",
        fillRule: "nonzero",
        opacity: 1,
      }}
    >
      <path
        d="M69.245 38.312a2 2 0 0 0-2 2v6.505c0 12.266-9.979 22.244-22.245 22.244s-22.245-9.979-22.245-22.244v-6.505a2 2 0 0 0-4 0v6.505c0 13.797 10.705 25.134 24.245 26.16V86h-9.126a2 2 0 0 0 0 4h22.252a2 2 0 0 0 0-4H47V72.978c13.54-1.026 24.245-12.363 24.245-26.16v-6.505a2 2 0 0 0-2-2.001z"
        style={{
          stroke: "none",
          strokeWidth: 1,
          strokeDasharray: "none",
          strokeLinecap: "butt",
          strokeLinejoin: "miter",
          strokeMiterlimit: 10,
          fill: "#000",
          fillRule: "nonzero",
          opacity: 1,
        }}
        transform="matrix(2.81 0 0 2.81 1.407 1.407)"
      />
      <path
        d="M45 59.809c8.481 0 15.382-6.9 15.382-15.382V15.382C60.382 6.9 53.481 0 45 0S29.618 6.9 29.618 15.382v29.044c0 8.482 6.901 15.383 15.382 15.383zM33.618 15.382C33.618 9.106 38.724 4 45 4s11.382 5.106 11.382 11.382v29.044c0 6.276-5.105 11.382-11.382 11.382-6.276 0-11.382-5.106-11.382-11.382V15.382z"
        style={{
          stroke: "none",
          strokeWidth: 1,
          strokeDasharray: "none",
          strokeLinecap: "butt",
          strokeLinejoin: "miter",
          strokeMiterlimit: 10,
          fill: "#000",
          fillRule: "nonzero",
          opacity: 1,
        }}
        transform="matrix(2.81 0 0 2.81 1.407 1.407)"
      />
    </g>
  </svg>
)
export default SvgComponent